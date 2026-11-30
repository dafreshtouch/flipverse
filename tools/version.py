#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 dafreshtouch
# SPDX-License-Identifier: MIT
"""Version unique de Flipverse : fichier VERSION, application.fam, CHANGELOG.md et badge des README.

Le projet suit le versionnage semantique MAJEUR.MINEUR.CORRECTIF. Toutes les apps partagent
la meme version ; fap_version (application.fam) reprend MAJEUR.MINEUR, car le firmware
n'accepte que deux nombres.

Usage :
  python3 tools/version.py                  affiche la version
  python3 tools/version.py check            verifie VERSION, application.fam et CHANGELOG.md
  python3 tools/version.py check --tag v1.2.0   idem, et que le tag correspond (CI de release)
  python3 tools/version.py release 1.2.0    prepare une version : VERSION, application.fam, badge,
                                            section [Non publie] du CHANGELOG -> [1.2.0] - date
  python3 tools/version.py release minor    idem, en augmentant major, minor ou patch
  python3 tools/version.py notes 1.2.0      affiche la section du CHANGELOG (notes de release)
"""

import datetime
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
VERSION_FILE = ROOT / "VERSION"
FAM = ROOT / "application.fam"
CHANGELOG = ROOT / "CHANGELOG.md"
READMES = [ROOT / "README.md", ROOT / "README.fr.md"]  # badge de version dans les deux langues
BADGE = re.compile(r"badge/version-(\d+\.\d+\.\d+)-")
REPO_URL = "https://github.com/dafreshtouch/flipverse"
UNRELEASED = "Non publié"
SEMVER = re.compile(r"^(\d+)\.(\d+)\.(\d+)$")


def read_version():
    version = VERSION_FILE.read_text(encoding="utf-8").strip()
    if not SEMVER.match(version):
        sys.exit(f"VERSION invalide : {version!r} (attendu MAJEUR.MINEUR.CORRECTIF)")
    return version


def fam_versions():
    return re.findall(r'fap_version="([^"]*)"', FAM.read_text(encoding="utf-8"))


def changelog_sections():
    return re.findall(r"^## \[([^\]]+)\]", CHANGELOG.read_text(encoding="utf-8"), re.M)


def section(version):
    text = CHANGELOG.read_text(encoding="utf-8")
    match = re.search(r"^## \[" + re.escape(version) + r"\][^\n]*\n(.*?)(?=^## \[|^\[[^\]]+\]: |\Z)", text, re.M | re.S)
    return match.group(1).strip() if match else None


def check(tag=None):
    errors = []
    version = read_version()
    short = ".".join(version.split(".")[:2])
    for found in fam_versions():
        if found != short:
            errors.append(f'application.fam : fap_version="{found}", attendu "{short}" (VERSION {version})')
    if not fam_versions():
        errors.append("application.fam : aucun fap_version")
    for readme in READMES:
        badge = BADGE.search(readme.read_text(encoding="utf-8")) if readme.exists() else None
        if badge and badge.group(1) != version:
            errors.append(f"{readme.name} : badge de version {badge.group(1)}, attendu {version}")
    sections = changelog_sections()
    if not sections or sections[0] != UNRELEASED:
        errors.append(f"CHANGELOG.md : la premiere section doit etre [{UNRELEASED}]")
    if tag is not None:
        if tag != "v" + version:
            errors.append(f"le tag {tag} ne correspond pas a VERSION ({version})")
        elif version not in sections:
            errors.append(f"CHANGELOG.md : pas de section [{version}] pour ce tag")
    for e in errors:
        print("erreur :", e, file=sys.stderr)
    if errors:
        sys.exit(1)
    print(f"ok : version {version}, fap_version {short}")


def release(target):
    current = read_version()
    major, minor, patch = (int(x) for x in current.split("."))
    bumps = {"major": f"{major + 1}.0.0", "minor": f"{major}.{minor + 1}.0", "patch": f"{major}.{minor}.{patch + 1}"}
    version = bumps.get(target, target)
    if not SEMVER.match(version):
        sys.exit(f"version invalide : {version}")
    if version in changelog_sections():
        sys.exit(f"CHANGELOG.md a deja une section [{version}]")
    notes = section(UNRELEASED)
    if not notes:
        sys.exit(f"la section [{UNRELEASED}] du CHANGELOG est vide : rien a publier")

    VERSION_FILE.write_text(version + "\n", encoding="utf-8")
    short = ".".join(version.split(".")[:2])
    fam = re.sub(r'fap_version="[^"]*"', f'fap_version="{short}"', FAM.read_text(encoding="utf-8"))
    FAM.write_text(fam, encoding="utf-8")
    for readme in READMES:
        if readme.exists():
            readme.write_text(BADGE.sub(f"badge/version-{version}-", readme.read_text(encoding="utf-8")), encoding="utf-8")

    today = datetime.date.today().isoformat()
    text = CHANGELOG.read_text(encoding="utf-8")
    text = text.replace(f"## [{UNRELEASED}]", f"## [{UNRELEASED}]\n\n## [{version}] - {today}", 1)
    previous = [s for s in changelog_sections() if SEMVER.match(s)]
    link = f"[{version}]: {REPO_URL}/" + (f"compare/v{previous[0]}...v{version}" if previous else f"releases/tag/v{version}")
    text = re.sub(
        r"^\[" + re.escape(UNRELEASED) + r"\]: .*$",
        f"[{UNRELEASED}]: {REPO_URL}/compare/v{version}...HEAD\n{link}",
        text,
        count=1,
        flags=re.M,
    )
    CHANGELOG.write_text(text, encoding="utf-8")
    print(f"version {version} preparee (fap_version {short}).")
    print("Ensuite :")
    print(f'  git commit -am "release: v{version}"')
    print("  fusionner dans main, puis :")
    print(f"  git tag -a v{version} -m \"Flipverse {version}\" && git push origin v{version}")


def main(argv):
    if not argv:
        print(read_version())
    elif argv[0] == "check":
        tag = argv[argv.index("--tag") + 1] if "--tag" in argv else None
        check(tag)
    elif argv[0] == "release" and len(argv) == 2:
        release(argv[1])
    elif argv[0] == "notes" and len(argv) == 2:
        notes = section(argv[1].lstrip("v"))
        if notes is None:
            sys.exit(f"pas de section [{argv[1]}] dans CHANGELOG.md")
        print(notes)
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main(sys.argv[1:])
