#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 dafreshtouch
# SPDX-License-Identifier: MIT
"""Tide tables for Marlin: convert official tables to the Flipper's CSV, export predictions.

    python3 tools/tides.py convert TABLE.xlsx [MORE.csv ...] -o Saint-Malo.csv --zone BRU --tz Europe/Paris
    python3 tools/tides.py export Brest --from 2027-01-01 --days 365 -o brest-2027.xlsx
    python3 tools/tides.py ports

convert  reads tide tables saved as CSV or Excel (.xlsx) and writes the CSV that Marlin
         reads from the SD card (apps_data/flipverse/tides/). It understands one tide per
         row (date, time, HW/LW, height) as well as one day per row (date then several
         times and heights), words for high and low water in several languages (HW/LW,
         High/Low, PM/BM, Pleamar/Bajamar, HW/NW...), column titles that say which
         columns are high or low waters, decimal commas and day-first dates. Without a
         type, the higher tides become the high waters.
         --tz gives the time zone of the times in the table: local (default: the times
         stay as they are, read in the --zone of the port), UTC, a fixed offset such as
         +01:00, or a zone name such as Europe/Paris (summer time included).
export   writes the high and low waters that Marlin predicts for one of its European
         ports, as CSV (the Flipper's format) or XLSX, for a date range.
ports    lists the European ports that export knows.

Only the Python standard library is needed.
"""

import argparse
import csv
import datetime as dt
import io
import json
import pathlib
import re
import sys
import unicodedata
import zipfile
from xml.etree import ElementTree as ET

ROOT = pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import tide_model  # noqa: E402

try:
    from zoneinfo import ZoneInfo
except ImportError:  # Python < 3.9
    ZoneInfo = None

ZONE_NAMES = {"LON": "Europe/London", "BRU": "Europe/Brussels", "UTC": "UTC"}
HIGH_WORDS = ("hw", "high", "pm", "pleine", "haute", "pleamar", "hoog", "hochwasser", "alta", "h")
LOW_WORDS = ("lw", "low", "bm", "basse", "bajamar", "laag", "nw", "niedrig", "baja", "l", "b", "n")
MONTHS = {
    # anglais, francais, espagnol, neerlandais, allemand, italien
    "jan": 1, "janv": 1, "janvier": 1, "enero": 1, "ene": 1, "januari": 1, "januar": 1, "gennaio": 1, "gen": 1,
    "feb": 2, "fev": 2, "fevr": 2, "fevrier": 2, "febrero": 2, "februari": 2, "februar": 2, "febbraio": 2,
    "mar": 3, "mars": 3, "marzo": 3, "maart": 3, "marz": 3, "maerz": 3,
    "apr": 4, "avr": 4, "avril": 4, "abril": 4, "abr": 4, "april": 4, "aprile": 4,
    "may": 5, "mai": 5, "mayo": 5, "mei": 5, "maggio": 5, "mag": 5,
    "jun": 6, "juin": 6, "junio": 6, "juni": 6, "giugno": 6, "giu": 6,
    "jul": 7, "juil": 7, "juillet": 7, "julio": 7, "juli": 7, "luglio": 7, "lug": 7,
    "aug": 8, "aout": 8, "agosto": 8, "ago": 8, "augustus": 8, "august": 8,
    "sep": 9, "sept": 9, "septembre": 9, "septiembre": 9, "september": 9, "settembre": 9, "set": 9,
    "oct": 10, "octobre": 10, "octubre": 10, "okt": 10, "oktober": 10, "ottobre": 10, "ott": 10,
    "nov": 11, "novembre": 11, "noviembre": 11, "november": 11,
    "dec": 12, "decembre": 12, "diciembre": 12, "dic": 12, "dez": 12, "december": 12, "dezember": 12, "dicembre": 12,
}
for _name in ("january", "february", "march", "june", "july", "october"):
    MONTHS[_name] = MONTHS[_name[:3]]


def plain(text):
    """Lower case, without accents."""
    text = unicodedata.normalize("NFKD", str(text)).encode("ascii", "ignore").decode()
    return text.lower().strip()


# ---------- Lecture des classeurs Excel (.xlsx) sans dependance ----------

NS = {"m": "http://schemas.openxmlformats.org/spreadsheetml/2006/main",
      "r": "http://schemas.openxmlformats.org/officeDocument/2006/relationships",
      "rel": "http://schemas.openxmlformats.org/package/2006/relationships"}
DATE_FORMAT_IDS = set(range(14, 23)) | {45, 46, 47}


def xlsx_rows(path, sheet=None):
    """Rows of a sheet of an .xlsx file: lists of str, float, or datetime for date cells."""
    z = zipfile.ZipFile(path)
    wb = ET.fromstring(z.read("xl/workbook.xml"))
    date1904 = any(p.get("date1904") in ("1", "true") for p in wb.iter(f"{{{NS['m']}}}workbookPr"))
    sheets = wb.findall("m:sheets/m:sheet", NS)
    if not sheets:
        raise SystemExit(f"{path}: no sheet")
    chosen = sheets[0]
    if sheet is not None:
        match = [s for s in sheets if s.get("name") == sheet]
        if not match and str(sheet).isdigit() and 1 <= int(sheet) <= len(sheets):
            match = [sheets[int(sheet) - 1]]
        if not match:
            raise SystemExit(f"{path}: no sheet {sheet} (sheets: {', '.join(s.get('name') for s in sheets)})")
        chosen = match[0]
    rid = chosen.get(f"{{{NS['r']}}}id")
    rels = ET.fromstring(z.read("xl/_rels/workbook.xml.rels"))
    target = next(r.get("Target") for r in rels.findall("rel:Relationship", NS) if r.get("Id") == rid)
    target = target.lstrip("/")
    sheet_path = target if target.startswith("xl/") else "xl/" + target
    shared = []
    if "xl/sharedStrings.xml" in z.namelist():
        for si in ET.fromstring(z.read("xl/sharedStrings.xml")).findall("m:si", NS):
            shared.append("".join(t.text or "" for t in si.iter(f"{{{NS['m']}}}t")))
    date_styles = set()
    if "xl/styles.xml" in z.namelist():
        st = ET.fromstring(z.read("xl/styles.xml"))
        custom = {int(f.get("numFmtId")): f.get("formatCode", "") for f in st.findall("m:numFmts/m:numFmt", NS)}
        xfs = st.find("m:cellXfs", NS)
        for i, xf in enumerate(xfs.findall("m:xf", NS) if xfs is not None else []):
            fid = int(xf.get("numFmtId", "0"))
            code = re.sub(r'"[^"]*"|\[[^\]]*\]', "", custom.get(fid, "")).lower()
            if fid in DATE_FORMAT_IDS or (fid in custom and re.search(r"[dmyhs]", code)):
                date_styles.add(i)
    base = dt.datetime(1904, 1, 1) if date1904 else dt.datetime(1899, 12, 30)
    rows = []
    for row in ET.fromstring(z.read(sheet_path)).iter(f"{{{NS['m']}}}row"):
        cells = {}
        for c in row.findall("m:c", NS):
            ref = c.get("r", "")
            col = 0
            for ch in re.match(r"[A-Z]*", ref).group(0):
                col = col * 26 + ord(ch) - 64
            col = col - 1 if col else len(cells)
            kind = c.get("t", "n")
            v = c.find("m:v", NS)
            if kind == "s" and v is not None:
                val = shared[int(v.text)]
            elif kind == "inlineStr":
                val = "".join(t.text or "" for t in c.iter(f"{{{NS['m']}}}t"))
            elif kind in ("str", "e") and v is not None:
                val = v.text or ""
            elif v is not None and v.text is not None:
                num = float(v.text)
                val = base + dt.timedelta(days=num) if int(c.get("s", "0")) in date_styles else num
            else:
                continue
            cells[col] = val
        if cells:
            rows.append([cells.get(i, "") for i in range(max(cells) + 1)])
    return rows


def xlsx_write(path, header, rows):
    """A minimal .xlsx with one sheet: header row then the rows (str or float)."""
    def col(i):
        s = ""
        i += 1
        while i:
            i, r = divmod(i - 1, 26)
            s = chr(65 + r) + s
        return s

    def cell(ref, v, style=0):
        if isinstance(v, (int, float)):
            return f'<c r="{ref}" s="{style}"><v>{v}</v></c>'
        v = str(v).replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")
        return f'<c r="{ref}" s="{style}" t="inlineStr"><is><t>{v}</t></is></c>'

    lines = []
    for r, values in enumerate([header] + rows):
        cells = "".join(cell(f"{col(c)}{r + 1}", v, 1 if r == 0 else 0) for c, v in enumerate(values))
        lines.append(f'<row r="{r + 1}">{cells}</row>')
    sheet = ('<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
             '<worksheet xmlns="http://schemas.openxmlformats.org/spreadsheetml/2006/main">'
             '<sheetViews><sheetView workbookViewId="0"><pane ySplit="1" topLeftCell="A2" activePane="bottomLeft" state="frozen"/></sheetView></sheetViews>'
             '<cols><col min="1" max="1" width="12" customWidth="1"/><col min="2" max="3" width="8" customWidth="1"/>'
             '<col min="4" max="4" width="11" customWidth="1"/></cols>'
             f'<sheetData>{"".join(lines)}</sheetData></worksheet>')
    files = {
        "[Content_Types].xml": '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
        '<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">'
        '<Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/>'
        '<Default Extension="xml" ContentType="application/xml"/>'
        '<Override PartName="/xl/workbook.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.sheet.main+xml"/>'
        '<Override PartName="/xl/worksheets/sheet1.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.worksheet+xml"/>'
        '<Override PartName="/xl/styles.xml" ContentType="application/vnd.openxmlformats-officedocument.spreadsheetml.styles+xml"/>'
        '</Types>',
        "_rels/.rels": '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
        '<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">'
        '<Relationship Id="rId1" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument" Target="xl/workbook.xml"/>'
        '</Relationships>',
        "xl/workbook.xml": '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
        '<workbook xmlns="http://schemas.openxmlformats.org/spreadsheetml/2006/main" '
        'xmlns:r="http://schemas.openxmlformats.org/officeDocument/2006/relationships">'
        '<sheets><sheet name="Tides" sheetId="1" r:id="rId1"/></sheets></workbook>',
        "xl/_rels/workbook.xml.rels": '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
        '<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships">'
        '<Relationship Id="rId1" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/worksheet" Target="worksheets/sheet1.xml"/>'
        '<Relationship Id="rId2" Type="http://schemas.openxmlformats.org/officeDocument/2006/relationships/styles" Target="styles.xml"/>'
        '</Relationships>',
        "xl/styles.xml": '<?xml version="1.0" encoding="UTF-8" standalone="yes"?>'
        '<styleSheet xmlns="http://schemas.openxmlformats.org/spreadsheetml/2006/main">'
        '<fonts count="2"><font><sz val="11"/><name val="Calibri"/></font><font><b/><sz val="11"/><name val="Calibri"/></font></fonts>'
        '<fills count="2"><fill><patternFill patternType="none"/></fill><fill><patternFill patternType="gray125"/></fill></fills>'
        '<borders count="1"><border><left/><right/><top/><bottom/><diagonal/></border></borders>'
        '<cellStyleXfs count="1"><xf numFmtId="0" fontId="0" fillId="0" borderId="0"/></cellStyleXfs>'
        '<cellXfs count="2"><xf numFmtId="0" fontId="0" fillId="0" borderId="0" xfId="0"/>'
        '<xf numFmtId="0" fontId="1" fillId="0" borderId="0" xfId="0" applyFont="1"/></cellXfs>'
        '</styleSheet>',
        "xl/worksheets/sheet1.xml": sheet,
    }
    with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED) as z:
        for name, text in files.items():
            z.writestr(name, text)


# ---------- Lecture des tables ----------

def csv_rows(path):
    raw = pathlib.Path(path).read_bytes()
    for enc in ("utf-8-sig", "cp1252", "latin-1"):
        try:
            text = raw.decode(enc)
            break
        except UnicodeDecodeError:
            continue
    sample = "\n".join(l for l in text.splitlines()[:50] if l.strip() and not l.lstrip().startswith("#"))
    delim = max(";\t,", key=lambda d: sample.count(d)) if sample else ","
    if sample.count(delim) == 0:
        delim = ","
    rows = [r for r in csv.reader(io.StringIO(text), delimiter=delim) if r and not r[0].lstrip().startswith("#")]
    return rows, delim


DATE_RE = [
    (re.compile(r"^(\d{4})[-/.](\d{1,2})[-/.](\d{1,2})"), (0, 1, 2)),
    (re.compile(r"^(\d{1,2})[-/.](\d{1,2})[-/.](\d{4})"), (2, 1, 0)),
    (re.compile(r"^(\d{1,2})[-/.](\d{1,2})[-/.](\d{2})(?!\d)"), (2, 1, 0)),
]
TIME_RE = re.compile(r"^(\d{1,2})[:hH](\d{2})(?::(\d{2}))?$")
NUM_RE = re.compile(r"^[-+]?\d+(?:[.,]\d+)?$")


def tokens(cell, decimal_comma):
    """Words of a cell: datetime, ('date', date), ('time', minutes), ('type', bool), ('num', float), ('word', str)."""
    if isinstance(cell, dt.datetime):
        if cell.hour or cell.minute:
            if cell.year > 1900:
                return [("date", cell.date()), ("time", cell.hour * 60 + cell.minute)]
            return [("time", cell.hour * 60 + cell.minute)]
        return [("date", cell.date())]
    if isinstance(cell, float):
        if 0 < cell < 1 and abs(cell * 1440 - round(cell * 1440)) < 1e-6:  # heure Excel sans format
            return [("time", int(round(cell * 1440)))]
        return [("num", cell)]
    out = []
    words = re.split(r"\s+", str(cell).strip())
    i = 0
    while i < len(words):
        w = words[i].strip("\"'()[]")
        p = plain(w)
        i += 1
        if not p:
            continue
        m = None
        for rx, order in DATE_RE:
            m = rx.match(p)
            if m:
                parts = [int(x) for x in m.groups()]
                y, mo, d = parts[order[0]], parts[order[1]], parts[order[2]]
                if y < 100:
                    y += 2000
                try:
                    out.append(("date", dt.date(y, mo, d)))
                except ValueError:
                    m = None
                    break
                rest = p[m.end():].lstrip("t ")
                if rest and TIME_RE.match(rest):
                    t = TIME_RE.match(rest)
                    out.append(("time", int(t.group(1)) * 60 + int(t.group(2))))
                break
        if m:
            continue
        t = TIME_RE.match(p)
        if t and int(t.group(1)) < 24 and int(t.group(2)) < 60:
            out.append(("time", int(t.group(1)) * 60 + int(t.group(2))))
            continue
        # "5 jan 2027", "05 janvier 2027", "5-Jan-2027"
        dm = re.match(r"^(\d{1,2})[-\s]?([a-z]+)\.?[-\s]?(\d{4})?$", p)
        if dm and dm.group(2).rstrip(".") in MONTHS:
            year = dm.group(3)
            if not year and i < len(words) and re.match(r"^\d{4}$", words[i]):
                year = words[i]
                i += 1
            if year:
                try:
                    out.append(("date", dt.date(int(year), MONTHS[dm.group(2).rstrip(".")], int(dm.group(1)))))
                    continue
                except ValueError:
                    pass
        if p.rstrip(".") in MONTHS and out and out[-1][0] == "num" and i < len(words) and re.match(r"^\d{4}$", words[i]):
            try:
                day = int(out.pop()[1])
                out.append(("date", dt.date(int(words[i]), MONTHS[p.rstrip(".")], day)))
                i += 1
                continue
            except ValueError:
                pass
        num = p.rstrip("m")
        if NUM_RE.match(num):
            if "," in num and not decimal_comma:
                continue
            out.append(("num", float(num.replace(",", "."))))
            continue
        if p in HIGH_WORDS or p.startswith(("high", "haute", "pleine", "pleamar", "hoch")):
            out.append(("type", True))
        elif p in LOW_WORDS or p.startswith(("low", "basse", "bajamar", "niedrig")):
            out.append(("type", False))
        else:
            out.append(("word", p))
    return out


def column_types(row):
    """Type given by a column title (High, PM, Low, BM...), or None."""
    out = {}
    for i, cell in enumerate(row):
        kinds = [t[1] for t in tokens(cell, True) if t[0] == "type"]
        if kinds:
            out[i] = kinds[0]
    return out


def read_events(rows, decimal_comma):
    """Events (date, minute, high or None, height or None) of the rows of a table."""
    events = []
    col_type = {}
    current = None
    for row in rows:
        toks = [(i, t) for i, cell in enumerate(row) for t in tokens(cell, decimal_comma)]
        if not any(t[0] in ("date", "time") for _, t in toks):
            ct = column_types(row)
            if ct:
                col_type = ct
            continue
        pending = None
        last = None
        for col, (kind, value) in toks:
            if kind == "date":
                current = value
            elif kind == "time" and current:
                last = {"date": current, "minute": value, "high": pending, "height": None}
                if last["high"] is None and col in col_type:
                    last["high"] = col_type[col]
                pending = None
                events.append(last)
            elif kind == "type":
                if last is not None and last["high"] is None and last["height"] is None:
                    last["high"] = value
                else:
                    pending = value
            elif kind == "num" and last is not None and last["height"] is None:
                if -5 < value < 20:
                    last["height"] = value
                    if last["high"] is None and col in col_type:
                        last["high"] = col_type[col]
    return events


def to_utc(date, minute, tz):
    """UTC datetime of a local date and minute in tz ('UTC', '+01:00' or a zone name)."""
    local = dt.datetime(date.year, date.month, date.day) + dt.timedelta(minutes=minute)
    m = re.match(r"^(?:utc|gmt)?([+-])(\d{1,2}):?(\d{2})?$", tz.lower())
    if tz.lower() in ("utc", "gmt", "z"):
        return local
    if m:
        off = int(m.group(2)) * 60 + int(m.group(3) or 0)
        return local - dt.timedelta(minutes=off if m.group(1) == "+" else -off)
    if ZoneInfo is None:
        raise SystemExit("zone names need Python 3.9 or later: use --tz UTC or an offset like +01:00")
    return local.replace(tzinfo=ZoneInfo(ZONE_NAMES.get(tz.upper(), tz))).astimezone(dt.timezone.utc).replace(tzinfo=None)


def convert(args):
    events = []
    for path in args.inputs:
        if path.lower().endswith((".xlsx", ".xlsm")):
            rows, comma = xlsx_rows(path, args.sheet), True
        else:
            rows, delim = csv_rows(path)
            comma = delim != ","
        found = read_events(rows, comma)
        print(f"{path}: {len(found)} tides", file=sys.stderr)
        events += found
    if not events:
        raise SystemExit("no tide found: one row needs a date and a time")
    scale = 0.3048 if args.feet else 1.0
    tz = args.tz
    out = []
    for e in events:
        if tz.lower() == "local":
            stamp = dt.datetime(e["date"].year, e["date"].month, e["date"].day) + dt.timedelta(minutes=e["minute"])
        else:
            stamp = to_utc(e["date"], e["minute"], tz)
        out.append([stamp, e["high"], None if e["height"] is None else e["height"] * scale])
    out.sort(key=lambda e: e[0])
    merged = []
    for e in out:  # doublons (tables qui se recouvrent)
        if merged and abs((e[0] - merged[-1][0]).total_seconds()) < 120 and e[1] == merged[-1][1]:
            continue
        merged.append(e)
    # Types manquants : pleine mer si plus haute que ses voisines
    for i, e in enumerate(merged):
        if e[1] is None:
            if e[2] is None:
                raise SystemExit(f"{e[0]:%Y-%m-%d %H:%M}: neither high/low nor height, cannot tell the tide")
            near = [merged[j][2] for j in (i - 1, i + 1) if 0 <= j < len(merged) and merged[j][2] is not None]
            e[1] = not near or e[2] >= sum(near) / len(near)
    zone = args.zone or ("LON" if "london" in tz.lower() or "lisbon" in tz.lower() else "BRU")
    name = args.name or pathlib.Path(args.output).stem
    lines = ["# Marlin tide table (tools/tides.py)", f"# name: {name[:15]}", f"# zone: {zone}",
             f"# times: {'local' if tz.lower() == 'local' else 'UTC'}", f"# datum: {args.datum[:5]}",
             f"# source: {', '.join(pathlib.Path(p).name for p in args.inputs)}", "date,time,tide,height_m"]
    for stamp, high, h in merged:
        lines.append(f"{stamp:%Y-%m-%d},{stamp:%H:%M},{'HW' if high else 'LW'}," + ("" if h is None else f"{h:.2f}"))
    pathlib.Path(args.output).write_text("\n".join(lines) + "\n")
    missing = sum(1 for e in merged if e[2] is None)
    print(f"{args.output}: {len(merged)} tides from {merged[0][0]:%Y-%m-%d} to {merged[-1][0]:%Y-%m-%d}"
          + (f", {missing} without height" if missing else "") + f"; copy it to apps_data/flipverse/tides/ on the SD card",
          file=sys.stderr)


# ---------- Export des predictions ----------

def load_ports():
    return json.loads((ROOT / "data" / "tide_ports.json").read_text())["ports"]


def find_port(name):
    ports = load_ports()
    key = plain(name).replace("-", " ")
    for p in ports:
        if plain(p["name"]).replace("-", " ") == key:
            return p
    match = [p for p in ports if key in plain(p["name"]).replace("-", " ")]
    if len(match) == 1:
        return match[0]
    raise SystemExit(f"unknown port {name}: python3 tools/tides.py ports lists them")


def export(args):
    p = find_port(args.port)
    first = dt.date.fromisoformat(args.start)
    zone = ZoneInfo(ZONE_NAMES[p["zone"]]) if (ZoneInfo and not args.utc) else None
    z0 = 0.0 if args.datum == "MSL" else p["z0_cm"] / 100.0
    model = tide_model.Port({k: (mm / 1000.0, cd / 100.0) for k, mm, cd in p["terms"]}, z0)
    rows = []
    for k in range(args.days):
        day = first + dt.timedelta(days=k)
        start = dt.datetime(day.year, day.month, day.day, tzinfo=zone or dt.timezone.utc)
        end = start + dt.timedelta(days=1)
        a = int(start.timestamp()) // 60
        b = int(end.timestamp()) // 60
        for t, h, high in model.extremes(a, b):
            stamp = dt.datetime.fromtimestamp(round(t) * 60, zone or dt.timezone.utc)
            rows.append((stamp, "HW" if high else "LW", round(h, 2)))
    datum = "MSL" if args.datum == "MSL" else p["datum"]
    times = "UTC" if (args.utc or zone is None) else "local"
    if args.output.lower().endswith(".xlsx"):
        header = ["Date", f"Time ({'UTC' if times == 'UTC' else ZONE_NAMES[p['zone']]})", "Tide", f"Height m ({datum})"]
        xlsx_write(args.output, header, [[f"{s:%Y-%m-%d}", f"{s:%H:%M}", kind, h] for s, kind, h in rows])
    else:
        lines = ["# Marlin tide table (tools/tides.py export: Marlin's prediction, not an official table)",
                 f"# name: {p['name']}", f"# zone: {p['zone']}", f"# times: {times}", f"# datum: {datum}",
                 "date,time,tide,height_m"]
        lines += [f"{s:%Y-%m-%d},{s:%H:%M},{kind},{h:.2f}" for s, kind, h in rows]
        pathlib.Path(args.output).write_text("\n".join(lines) + "\n")
    print(f"{args.output}: {len(rows)} tides at {p['name']} ({datum}, times {times})", file=sys.stderr)


def ports(args):
    for p in load_ports():
        print(f"{p['region']:16s} {p['name']:15s} datum {p['datum']:3s} zone {p['zone']}  MSL {p['z0_cm'] / 100:.2f} m")


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0], formatter_class=argparse.RawDescriptionHelpFormatter,
                                 epilog=__doc__.split("\n\n", 2)[2])
    sub = ap.add_subparsers(dest="cmd", required=True)
    c = sub.add_parser("convert", help="CSV or XLSX tide tables to the Flipper's CSV")
    c.add_argument("inputs", nargs="+")
    c.add_argument("-o", "--output", required=True)
    c.add_argument("--name", help="port name shown on the Flipper (15 characters)")
    c.add_argument("--zone", help="time zone of the port on the Flipper: BRU (default), LON...")
    c.add_argument("--tz", default="local", help="zone of the times in the table: local, UTC, +01:00, Europe/Paris...")
    c.add_argument("--datum", default="CD", help="datum of the heights, as shown (5 characters)")
    c.add_argument("--feet", action="store_true", help="heights are in feet")
    c.add_argument("--sheet", help="sheet name or number in an XLSX file (default: the first)")
    c.set_defaults(func=convert)
    e = sub.add_parser("export", help="Marlin's predictions for a European port, as CSV or XLSX")
    e.add_argument("port")
    e.add_argument("--from", dest="start", default=dt.date.today().isoformat(), help="first day, YYYY-MM-DD")
    e.add_argument("--days", type=int, default=31)
    e.add_argument("--datum", choices=["CD", "MSL"], default="CD", help="CD: the port's chart datum (or LAT); MSL")
    e.add_argument("--utc", action="store_true", help="times in UTC instead of the port's local time")
    e.add_argument("-o", "--output", required=True, help="file .csv or .xlsx")
    e.set_defaults(func=export)
    p = sub.add_parser("ports", help="list the European ports")
    p.set_defaults(func=ports)
    args = ap.parse_args(argv)
    args.func(args)


if __name__ == "__main__":
    main()
