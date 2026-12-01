Marlin tide tables
==================

Put your own tide tables here, as CSV files (name.csv). Marlin shows each of them as a port
in the region "My tables" of Tide port, after a restart of the app. Up to 12 files.

The first lines can give the port's name, its time zone and the datum of the heights:

    # name: Saint-Malo
    # zone: BRU          (Brussels/Paris time; LON for UK and Portugal time; UTC...)
    # times: local       (or UTC)
    # datum: ZH

Then one tide per line: date, time, HW or LW, height in metres (optional):

    2027-01-05,03:12,HW,10.85
    2027-01-05,09:40,LW,2.10

Also accepted: semicolons (then 10,85), tabs or spaces between the fields; dates written
05/01/2027; High/Low, PM/BM, Pleamar/Bajamar, HW/NW for the tide. Without HW or LW, the
higher tides are the high waters.

On a computer, tools/tides.py (in the Flipverse repository) converts official tables saved
as CSV or Excel (.xlsx) to this form:

    python3 tools/tides.py convert table.xlsx -o Saint-Malo.csv --tz Europe/Paris
