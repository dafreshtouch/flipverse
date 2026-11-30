# Changelog

Toutes les évolutions notables de Flipverse sont notées ici, de la plus récente à la plus
ancienne.

Le format suit [Keep a Changelog](https://keepachangelog.com/fr/1.1.0/) et le projet suit le
[versionnage sémantique](https://semver.org/lang/fr/) : `MAJEUR.MINEUR.CORRECTIF`. Toutes
les apps partagent une seule version, celle du fichier `VERSION` ; `fap_version` dans
`application.fam` en reprend `MAJEUR.MINEUR`. La marche à suivre pour publier une version est
dans le [README](README.fr.md#versions-et-releases), section *Versions et releases*.

## [Non publié]

Première version suivie, et naissance de **Flipverse** : les apps sont regroupées par
domaine, une app par domaine, toutes rangées dans `Apps > Flipverse`. Avant elle, il y avait
cinq apps sans version publiée (Flippywood, FW Screensavers, FW Space & Clock, FW Docking,
FW Marine, en `fap_version` 0.8 ou 0.9).

### Ajouté

- **Flippywood** (cinéma) : accessoires de tournage (Hacker terminal avec texte
  personnalisable, Access granted, Access denied, Countdown, Download bar), simulateur de
  boot (PC BIOS, DOS prompt, 8-bit BASIC, Unix console, Desktop 1990) et, nouveaux, les
  outils de plateau : clap numérique avec timecode à l'heure du jour (23,976 à 30 i/s, drop
  frame compris), calcul de timelapse avec minuteur, filtre ND avec compte à rebours de pose,
  profondeur de champ et hyperfocale, golden hour.
- **Skywave** (radio) : encyclopédie de 30 stations ondes courtes avec récepteur, décodeur
  simulé, horaires et fiches ; DCF77, WWV, CHU et les balises NCDXF en temps réel.
- **Space Shuttle** (espace) : traceur ISS, Tiangong et Hubble par SGP4 (carte, données,
  passages, ciel, globe), planètes, heure de Mars, Voyager, phase de lune, et le jeu
  d'amarrage (six axes, physique newtonienne, trois niveaux).
- **Marlin** (mer) : marées de la côte belge, de l'Escaut et des ports voisins (table, courbe,
  vives-eaux et mortes-eaux), profondeur selon le tirant d'eau, cap et distance entre ports,
  lune et soleil.
- **Afterglow** (écrans de veille) : 15 animations. Retro (Starfield, Code rain, Pipes,
  3D maze, Flying floppies), Demoscene (Bouncing logo, Game of life, Fire, Tunnel, Plasma,
  Lissajous) et Space (Rocket launch, Hyperspace, Starship, Docking).
- **Chronoflip** (horloges) : horloges binaire, Nixie, à palettes et analogique,
  chronomètre, Pomodoro, calendrier, phase de lune, soleil et golden hour.
- **Ohm Sweet Ohm** (électronique, nouvelle) : code couleur des résistances à 4 ou 5 bagues
  avec la série E, résistance de LED, meilleure paire E24 pour un pont diviseur, NE555 en
  astable (avec écoute sur le haut-parleur), bases numériques sur 8 ou 16 bits.
- Réglages partagés par toutes les apps sur la carte SD : son, thème, grand écran, Home zone
  (12 villes, heure d'été comprise).
- **Grand écran** (option *Big screen* de toutes les apps) : l'écran de l'app s'affiche en grand
  sur le boîtier Deck, relié au port GPIO, dont les boutons pilotent l'app. Dans `deck/` :
  firmware ESP32-S3 (écran 3,5" ST7796 ou 2,8" ILI9341, palettes, styles de pixels), boîtier
  OpenSCAD avec ses STL, prototype 3D interactif qui fait tourner les vraies apps,
  documentation de montage ; workflow `deck.yml`.
- Émulateur (`emulator/`) : le vrai code C des apps compilé en WebAssembly, avec écran
  128 × 64, touches, son, horloge réglable et carte SD, en une seule page HTML. Version
  native avec AddressSanitizer et UBSan pour les captures d'écran et le test de fumée.
- Versionnage : fichier `VERSION`, ce changelog, `tools/version.py` pour vérifier et préparer
  une version, workflow `release.yml` qui publie à chaque tag `vX.Y.Z` un pack prêt pour la
  carte SD, les `.fap` et l'émulateur.
- CI : vérification de la version, compilation stricte comme ufbt, test de fumée de chaque
  app sous sanitizers et émulateur téléchargeable à chaque push.
- Licence MIT (`LICENSE`), `AUTHORS.md` (auteur, part écrite par Claude),
  `THIRD_PARTY_NOTICES.md` (u8g2, polices, données), `CONTRIBUTING.md`, et identifiant
  SPDX dans chaque fichier source.

### Modifié

- Les apps changent de nom et de fichier : la radio quitte Flippywood pour Skywave,
  FW Screensavers devient Afterglow, FW Space & Clock se partage entre Space Shuttle et
  Chronoflip, FW Docking rejoint Space Shuttle, FW Marine devient Marlin.
- Le dossier de données devient `apps_data/flipverse/` ; au premier lancement, les fichiers
  de `apps_data/flippywood/` y sont recopiés.
- Le logo qui rebondit dans Afterglow affiche FLIPVERSE.
- Dépôt réorganisé : le code dans `src/`, les icônes dans `icons/`, les fichiers de la carte
  SD (`tle.txt`, exemple de `terminal.txt`) dans `data/`. Chaque fichier source commence par
  un en-tête uniforme : nom, apps qui l'utilisent, rôle, licence.
- README réécrit pour l'écosystème, avec une partie développement, en anglais
  (`README.md`) et en français (`README.fr.md`).
- Le dépôt GitHub s'appelle désormais `dafreshtouch/flipverse` (les anciens liens
  `flippywood` redirigent).
- Mise à jour hebdomadaire des TLE : une seule release `data` remise à jour chaque lundi, au
  lieu d'une nouvelle release par semaine.

[Non publié]: https://github.com/dafreshtouch/flipverse/commits/dev
