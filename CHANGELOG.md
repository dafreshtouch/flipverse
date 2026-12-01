# Changelog

Toutes les évolutions notables de Flipverse sont notées ici, de la plus récente à la plus
ancienne.

Le format suit [Keep a Changelog](https://keepachangelog.com/fr/1.1.0/) et le projet suit le
[versionnage sémantique](https://semver.org/lang/fr/) : `MAJEUR.MINEUR.CORRECTIF`. Toutes
les apps partagent une seule version, celle du fichier `VERSION` ; `fap_version` dans
`application.fam` en reprend `MAJEUR.MINEUR`. La marche à suivre pour publier une version est
dans le [README](README.fr.md#versions-et-releases), section *Versions et releases*.

## [Non publié]

Première version suivie, et naissance de **Flipverse** : huit apps, une par domaine, toutes rangées dans `Apps > Flipverse`. Avant elle, il y avait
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
  d'amarrage (six axes, physique newtonienne, trois niveaux). Nouveaux : **Eclipses** (les
  16 prochaines éclipses de Soleil et de Lune, ce qu'on en voit depuis la Home zone, fiche
  dessinée de chacune), **Moon tracker** (lever, coucher et hauteur de la Lune, distance,
  périgée, apogée, super lune) et **Orbit lab** (orbite, transfert de Hohmann, équation de
  la fusée, pour la Terre, la Lune et Mars). Lune et Soleil à quelques secondes d'arc,
  vérifiés contre PyEphem et le catalogue d'éclipses de la NASA
  (`emulator/tests/moon_test.py`).
- **Marlin** (mer) : marées de la côte belge, de l'Escaut et des ports voisins (table, courbe,
  vives-eaux et mortes-eaux), profondeur selon le tirant d'eau, cap et distance entre ports,
  lune et soleil, et, nouvelle, une page Navigation : cap à suivre avec le courant (vitesse
  fond, durée, heure d'arrivée), vitesse-temps-distance, distance de l'horizon et portée
  géographique des feux, mouillage (chaîne à filer, rayon d'évitage), échelle de Beaufort.
- **Sextant** (ciel et navigation astronomique, nouvelle) : les 57 étoiles de navigation de
  l'almanach nautique et Polaris, en liste ou sur une carte du ciel ; latitude par la
  méridienne du Soleil, avec les corrections du sextant ; horloge astro (jour julien, temps
  sidéral, équation du temps, temps GPS) ; calendrier des 13 principaux essaims d'étoiles
  filantes avec le radiant et la Lune ; phase de lune.
- **Afterglow** (écrans de veille) : 15 animations. Retro (Starfield, Code rain, Pipes,
  3D maze, Flying floppies), Demoscene (Bouncing logo, Game of life, Fire, Tunnel, Plasma,
  Lissajous) et Space (Rocket launch, Hyperspace, Starship, Docking).
- **Chronoflip** (horloges) : horloges binaire, Nixie, à palettes et analogique,
  chronomètre, Pomodoro, calendrier, phase de lune, soleil et golden hour.
- **Ohm Sweet Ohm** (électronique, nouvelle) : code couleur des résistances à 4 ou 5 bagues
  avec la série E, résistance de LED, meilleure paire E24 pour un pont diviseur, NE555 en
  astable (avec écoute sur le haut-parleur), bases numériques sur 8 ou 16 bits.
- Aide sur le Flipper pour Marlin et Space Shuttle : maintenir OK sur une entrée du menu
  explique l'écran (ce qu'il montre, les touches, comment lire le résultat, les limites et la
  précision), puis OK l'ouvre ; une entrée **Guide** présente l'app. Moteur commun
  (`src/help.c`), textes dans `src/help_marlin.c` et `src/help_space_shuttle.c`.
- Réglages partagés par toutes les apps sur la carte SD : son, thème, Home zone (12 villes,
  heure d'été comprise).
- Émulateur (`emulator/`) : le vrai code C des apps compilé en WebAssembly sur un runtime
  qui fait ce que fait le firmware (threads furi coopératifs, files de messages, mutex,
  timers, GUI avec view ports, ViewDispatcher, SceneManager et les modules Submenu,
  VariableItemList, TextInput, Popup, DialogEx, TextBox, Widget…, notifications du firmware,
  carte SD, dialogues). Chaque app fait tourner sa vraie boucle principale ; dans le
  navigateur, les attentes passent par Asyncify de Binaryen. Une seule page HTML au style des
  affiches Flipverse : appareil crème, cartouches avec une étiquette néon par app, journal,
  carte SD, horloge réglable, anglais et français. Version native avec AddressSanitizer et
  UBSan pour les captures d'écran et les tests.
- `emulator/flipemu.py`, pour les autres développeurs : fait tourner **n'importe quelle app
  Flipper** à partir de son dossier (`application.fam`), comme ufbt. `serve` recompile et
  recharge la page à chaque sauvegarde, `build` produit une page et un `.wasm` à déposer sur
  n'importe quelle page de l'émulateur, `run` l'exécute en natif avec un script de touches.
  Icônes de `fap_icon_assets` générées comme fbt ; les fonctions non émulées (GPIO, radio,
  NFC…) se lient, écrivent dans le journal et renvoient 0.
- Deux apps d'exemple, modèles pour démarrer : Hello Flipper (boucle classique) et Widgets
  Tour (ViewDispatcher, SceneManager et tous les modules), compilées aussi par ufbt en CI.
- Versionnage : fichier `VERSION`, ce changelog, `tools/version.py` pour vérifier et préparer
  une version, workflow `release.yml` qui publie à chaque tag `vX.Y.Z` un pack prêt pour la
  carte SD, les `.fap` et l'émulateur.
- CI : vérification de la version, compilation stricte comme ufbt, calculs du ciel vérifiés
  contre PyEphem (`emulator/tests/celestial_test.py`), test de fumée de chaque app sous
  sanitizers, images identiques en WebAssembly et en natif, et émulateur téléchargeable à
  chaque push.
- Dépôt : modèles d'issue et de pull request, `.editorconfig`, Dependabot pour les actions
  GitHub.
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
