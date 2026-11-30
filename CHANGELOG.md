# Changelog

Toutes les évolutions notables de Flippywood sont notées ici, de la plus récente à la plus
ancienne.

Le format suit [Keep a Changelog](https://keepachangelog.com/fr/1.1.0/) et le projet suit le
[versionnage sémantique](https://semver.org/lang/fr/) : `MAJEUR.MINEUR.CORRECTIF`. Toutes
les apps partagent une seule version, celle du fichier `VERSION` ; `fap_version` dans
`application.fam` en reprend `MAJEUR.MINEUR`. La marche à suivre pour publier une version est
dans le README, section *Versions et releases*.

## [Non publié]

Première version suivie : elle regroupe les cinq apps et la remise en ordre du dépôt. Avant
elle, les apps n'avaient pas de version publiée (`fap_version` valait 0.8, et 0.9 pour
FW Marine).

### Ajouté

- **Flippywood** : accessoires de tournage (Hacker terminal avec texte personnalisable,
  Access granted, Access denied, Countdown, Download bar), simulateur de boot (PC BIOS, DOS
  prompt, 8-bit BASIC, Unix console, Desktop 1990), et encyclopédie de 30 stations ondes
  courtes avec récepteur, décodeur simulé, horaires et fiches ; DCF77, WWV, CHU et les
  balises NCDXF en temps réel.
- **FW Screensavers** : 15 écrans de veille. Retro (Starfield, Code rain, Pipes, 3D maze,
  Flying floppies), Demoscene (Bouncing logo, Game of life, Fire, Tunnel, Plasma, Lissajous) et
  Space (Rocket launch, Hyperspace, Starship, Docking).
- **FW Space & Clock** : traceur ISS, Tiangong et Hubble par SGP4 (carte, données, passages,
  ciel, globe), planètes, heure de Mars, Voyager ; horloges et outils (binaire, Nixie, à
  palettes, analogique, chronomètre, Pomodoro, calendrier, phase de lune, soleil et golden
  hour).
- **FW Docking** : jeu d'amarrage à une station spatiale, six axes, physique newtonienne,
  trois niveaux.
- **FW Marine** : marées de la côte belge, de l'Escaut et des ports voisins (table, courbe,
  vives-eaux et mortes-eaux), profondeur selon le tirant d'eau, cap et distance entre ports,
  lune et soleil.
- **FW Toolbox** : outils de tournage (clap numérique avec timecode, timelapse, filtre ND et
  pose longue, profondeur de champ) et d'électronique (code couleur des résistances,
  résistance de LED, pont diviseur, NE555, bases numériques).
- Réglages partagés par toutes les apps sur la carte SD : son, thème, grand écran, Home
  zone (12 villes, heure d'été comprise).
- Émulateur (`emulator/`) : le vrai code C des apps compilé en WebAssembly, avec écran
  128 × 64, touches, son, horloge réglable et carte SD, en une seule page HTML. Version
  native avec AddressSanitizer et UBSan pour les captures d'écran et le test de fumée.
- Versionnage : fichier `VERSION`, ce changelog, `tools/version.py` pour vérifier et préparer
  une version, workflow `release.yml` qui publie les `.fap` et l'émulateur à chaque tag
  `vX.Y.Z`.
- CI : vérification de la version, test de fumée des cinq apps sous sanitizers et
  émulateur téléchargeable à chaque push.
- **Grand écran** (option *Big screen* de toutes les apps) : l'écran de l'app s'affiche en grand
  sur le boîtier Flippywood Deck, relié au port GPIO, dont les boutons pilotent l'app. Dans
  `deck/` : firmware ESP32-S3 (écran 3,5" ST7796 ou 2,8" ILI9341, palettes, styles de
  pixels), boîtier OpenSCAD avec ses STL, documentation de montage ; workflow `deck.yml`.
- Licence MIT (`LICENSE`), `AUTHORS.md` (auteur, part écrite par Claude),
  `THIRD_PARTY_NOTICES.md` (u8g2, polices, données), `CONTRIBUTING.md`, et identifiant
  SPDX dans chaque fichier source.

### Modifié

- Dépôt réorganisé : le code dans `src/`, les icônes dans `icons/`, les fichiers de la carte
  SD (`tle.txt`, exemple de `terminal.txt`) dans `data/`.
- Chaque fichier source commence par un en-tête uniforme : nom, apps qui l'utilisent, rôle.
- README réécrit et complété pour les cinq apps, avec une partie développement.
- Mise à jour hebdomadaire des TLE : une seule release `data` remise à jour chaque lundi, au
  lieu d'une nouvelle release par semaine.

[Non publié]: https://github.com/dafreshtouch/flippywood/commits/dev
