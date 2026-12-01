# Changelog

Toutes les évolutions notables de Flipverse sont notées ici, de la plus récente à la plus
ancienne.

Le format suit [Keep a Changelog](https://keepachangelog.com/fr/1.1.0/) et le projet suit le
[versionnage sémantique](https://semver.org/lang/fr/) : `MAJEUR.MINEUR.CORRECTIF`. Toutes
les apps partagent une seule version, celle du fichier `VERSION` ; `fap_version` dans
`application.fam` en reprend `MAJEUR.MINEUR`. La marche à suivre pour publier une version est
dans le [README](README.fr.md#versions-et-releases), section *Versions et releases*.

## [Non publié]

### Ajouté

- **Grand écran : le Flipverse Deck.** Toutes les apps ont une ligne **Big screen** dans leur
  menu principal (OFF, Wait, ON, Busy ; mémorisée dans `settings.bin`, format 4, qui relit le
  format 3). Activée, l'app envoie chaque image au boîtier ESP32-S3 + écran 3,5" par l'USART
  du port GPIO (broches 13 et 14, 921 600 bauds, seulement les octets qui changent), et les
  boutons du boîtier (croix, OK, Retour : appuis courts, longs et répétés) pilotent l'app par
  le même chemin que les touches du Flipper, qui continuent de marcher. Le bouton MODE
  (couleurs, luminosité, style des pixels) reste dans le boîtier. Code : `src/deck.c`,
  protocole partagé avec le firmware dans `src/deck_proto.h`. Repris du prototype de
  Flippywood et étendu aux dix-huit apps.
- `deck/` : firmware du boîtier (PlatformIO, écrans ST7796 3,5" et ILI9341 2,8", couleurs
  par défaut pour chaque app), pièces OpenSCAD et STL, câblage et montage
  (`deck/README.md`). Le workflow `deck.yml` compile le firmware et exporte les STL.
- Émulateur : ports série (`furi_hal_serial.h`, `furi_hal_serial_control.h`), callbacks
  d'image de la GUI (`gui_add_framebuffer_callback`) et un Deck simulé sur l'USART
  (`runtime/serial.c`, `runtime/sim_deck.c`), avec ses boutons dans le panneau Capteurs et
  les paramètres `deck`, `deck_key`, `deck_link`, `deck_frames`, `deck_match`. Nouvelle étape
  `expect:CLÉ=VALEUR` des exécutions natives et WebAssembly. `tests/deck_test.py` vérifie que
  le boîtier montre exactement l'écran du Flipper, que ses touches donnent le même écran que
  celles du Flipper, le débranchement et la mémorisation.

### Modifié

- `src/hw.c` est compilé dans toutes les apps : la sortie 5 V et la pause du service
  Expansion se comptent, pour que le grand écran et le tube Geiger de Becquerel les partagent
  sans que l'un coupe l'autre.

## [0.10.0] - 2026-12-01

### Modifié

- **Sécurité du dépôt** : `SECURITY.md` (signalement privé des failles), `CODEOWNERS`,
  mises à jour Dependabot regroupées en une PR par mois, `.gitignore` qui écarte `.env` et
  les clés. Les workflows sont en lecture seule par défaut (seuls les jobs qui publient
  peuvent écrire), ne gardent le jeton git que pour pousser les données de la semaine, et
  leurs actions sont épinglées par SHA : `actions/checkout` v7, `actions/upload-artifact` v7,
  `actions/download-artifact` v4.3, `flipperzero-ufbt-action` v0.1.4.
- **Une build par firmware** : chaque release publie un pack carte SD et un jeu de `.fap`
  pour le firmware officiel, Unleashed et Momentum
  (`flipverse-X.Y.Z-<firmware>-sd-card.zip`, `<app>-<firmware>.fap`, avec `official`,
  `unleashed` ou `momentum`). Un `.fap` ne se lance que sur un firmware de la même version
  d'API, et Momentum (API 87) n'en est pas au même point que l'officiel et Unleashed (API 88) :
  les `.fap` de la 0.9.0, compilés pour Momentum seulement, donnent une erreur d'API sur les
  deux autres. Les notes de release donnent la version d'API de chaque build ; le README
  explique comment reconnaître son firmware.
- La petite police 5x7 des apps (`FontBatteryPercent`, propre à Momentum et Unleashed) est
  maintenant embarquée dans chaque `.fap` (`hh_font_small`, `src/gfx.c`) : le firmware
  officiel ne l'a pas, et les apps ne compilaient pas pour lui. Rendu inchangé. L'exemple
  Widgets Tour inclut `storage/storage.h` pour `EXT_PATH` et n'a plus de ligne verrouillée
  (`variable_item_set_locked`, absent du firmware officiel).
- `build.yml` compile les apps et les exemples de l'émulateur pour les trois firmwares ; le
  nom de chaque artifact donne le firmware et sa version d'API. Le nouveau workflow
  réutilisable `fap.yml` fait la même compilation pour `release.yml` et `update-data.yml`.
- La release `data` hebdomadaire publie elle aussi les `.fap` des trois firmwares : le lien
  stable de Space Shuttle devient `…/releases/download/data/space_shuttle-<firmware>.fap`
  (de même pour Uplink).

- `release.yml` publie aussi la release quand `main` reçoit un `VERSION` sans release : il
  crée alors lui-même le tag `vX.Y.Z` sur ce commit. Pousser le tag n'est plus nécessaire.
- Les jobs qui construisent l'émulateur (`build.yml`, `release.yml`) tournent sur Ubuntu
  24.04, comme le développement : sur `ubuntu-latest`, passé à Ubuntu 26.04, d'autres
  versions de la libm faisaient différer d'un chiffre l'écran d'Uplink entre WebAssembly et
  natif, et le test de comparaison échouait.

## [0.9.0] - 2026-12-01

Première version suivie, et naissance de **Flipverse** : dix-huit apps, chacune avec son
domaine, toutes rangées dans `Apps > Flipverse`. Avant elle, il y avait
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
- **Marlin** (mer) : marées de 82 ports, de la côte belge et de l'Escaut à la Méditerranée et
  au Royaume-Uni (table, courbe, vives-eaux et mortes-eaux), tes propres tables de marée,
  profondeur selon le tirant d'eau, cap et distance entre ports, lune et soleil, et, nouvelle,
  une page Navigation : cap à suivre avec le courant (vitesse fond, durée, heure d'arrivée),
  vitesse-temps-distance, distance de l'horizon et portée géographique des feux, mouillage
  (chaîne à filer, rayon d'évitage), échelle de Beaufort.
- **Marlin, marées de 73 grands ports européens** en plus des 9 ports belges et de l'Escaut,
  rangés par région : Hauts-de-France, Normandy, Brittany, Bay of Biscay, North Spain,
  Portugal, Gulf of Cadiz, Spain (Med), France (Med), Italy, UK South, UK East, UK West,
  North Sea. Prédiction harmonique générique (nombres de Doodson et corrections nodales) avec
  les constantes de TICON-3 (Hart-Davis, Dettmering, Seitz 2022, DGFI-TUM, CC BY 4.0) :
  39 composantes, et pour chaque port le marégraphe à moins de 2,5 km qui colle le mieux aux
  observations récentes. Dix ondes d'eau peu profonde absentes de TICON-3 sont ajustées sur
  trois mois d'observations (septembre à novembre 2026) de l'IOC Sea Level Station Monitoring
  Facility (VLIZ / UNESCO-IOC), là où elles améliorent la prédiction. Hauteurs au-dessus du
  zéro des cartes des tables officielles (CD, ports français et britanniques) ou de la plus
  basse mer astronomique calculée sur 2020-2038 (LAT, ailleurs) ; OK long : niveau moyen
  (MSL). Les doubles pleines mers d'une tenue du plein (Le Havre, Portsmouth…) sont montrées
  comme une seule. Vérifié contre les prédictions officielles du UK Hydrographic Office
  (17 ports : erreur médiane de 2 à 10 minutes, biais de hauteur sous 11 cm environ) et
  contre les marées mesurées en France et en Espagne (écart médian de 4 à 13 minutes et de 5
  à 15 cm) ; en Méditerranée, où la marée ne fait que 10 à 40 cm, heures bonnes à une
  demi-heure près.
  Southampton est laissé de côté (seul enregistrement utilisable trop ancien, double pleine
  mer à une heure des heures officielles). Constantes écrites par `tools/gen_tides.py` dans
  `src/tide_ports.inc` et `data/tide_ports.json` (adaptées de TICON-3, CC BY 4.0) ;
  `tools/tide_model.py` est la même prédiction en Python.
- **Marlin, Tide port** : deuxième entrée du menu, pour choisir le port région par région
  (nombre de ports de chaque région, un point sur le port utilisé et sa région) ; **OK** sur
  un port ouvre sa Tide table.
- **Marlin, tes propres tables de marée** : les fichiers CSV de `apps_data/flipverse/tides/`
  (12 au plus, lus au lancement) deviennent des ports de la région **My tables**. En-têtes
  facultatifs `# name`, `# zone`, `# times`, `# datum`, puis une marée par ligne (date,
  heure, HW ou LW, hauteur facultative) ; virgules, points-virgules ou tabulations, virgule
  décimale, dates `05/01/2027`, High/Low, PM/BM, Pleamar/Bajamar, HW/NW. Le pack pour la
  carte SD y met un `README.txt` qui explique le format ; la carte SD de l'émulateur reçoit
  aussi `Example.csv` (une prédiction de Saint-Malo). `tools/tides.py` (bibliothèque standard
  de Python seulement) convertit les tables officielles enregistrées en CSV ou en Excel
  (.xlsx) vers ce format (`convert`), exporte les prédictions de Marlin en CSV ou en XLSX
  (`export`) et liste les ports (`ports`).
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
- **Squawk** (aviation, nouvelle) : le calculateur de vol des pilotes (E6B) : triangle des
  vitesses dessiné, vent de travers sur une piste, altitude-pression, altitude-densité,
  vitesse vraie et Mach, carburant et réserve, atmosphère standard OACI ; aide-mémoire avec
  l'alphabet OACI et son morse joué au buzzer et sur la LED, un transpondeur et ses codes
  spéciaux, les signaux lumineux de la tour sur la LED. Réglages dans `squawk.bin`.
- **Mendeleev** (chimie, nouvelle) : les 118 éléments sur un seul écran, un motif par
  famille, et la fiche de chaque élément ; masse molaire d'une formule ou de 17 formules toutes
  faites, composition, grammes en moles ; 25 constantes CODATA 2022 ; convertisseur d'unités.
  Données tirées du paquet Python `mendeleev` par `tools/gen_elements.py`
  (`src/elements.inc`). Réglages dans `mendeleev.bin`.
- **Liftoff** (fusée modèle réduit, nouvelle) : 13 moteurs certifiés Estes et AeroTech avec
  leur courbe de poussée (thrustcurve.org, par `tools/gen_motors.py` vers `src/motors.inc`),
  simulateur d'apogée avec traînée et retard d'éjection conseillé, courbe de vol, taille du
  parachute, distances de sécurité de la NAR (taille du terrain par classe, distance des
  spectateurs), compte à rebours avec la LED et le buzzer, qui n'allume jamais rien.
  Réglages dans `liftoff.bin`.
- **Touchdown** (jeu d'atterrissage, nouvelle) : approche finale vue du cockpit, piste en
  perspective, PAPI à l'écran et sur la LED, quatre niveaux (calme, vent de travers, rafales,
  piste courte), arrondi où les flèches deviennent le palonnier, note sur 1000, meilleurs
  scores dans `touchdown.bin`.
- **Slingshot** (jeu de réflexion, nouvelle) : 12 niveaux d'assistance gravitationnelle,
  planètes fixes ou en orbite, visée en pointillés, poussées en vol, trois étoiles par niveau ;
  un solveur dans les tests vérifie chaque niveau et son par. Étoiles dans `slingshot.bin`.
- **Thermal** (variomètre, nouvelle) : capteur de pression BMP280 ou BME280 sur l'I2C du GPIO
  (broches 9 3V3, 18 GND, 15 SDA, 16 SCL ; adresse 0x76 ou 0x77), filtre de Kalman, bips de
  montée et son de descente, moyenne de la thermique, graphique sur 2 minutes, journal de vol
  CSV `thermal_AAAAMMJJ_HHMM.csv`, QNH ou altitude connue, mètres ou pieds, écran de
  branchement. Réglages dans `thermal.bin`.
- **Richter** (sismographe, nouvelle) : accéléromètre MPU6050 sur l'I2C (adresse 0x68 ou
  0x69), lu par sa FIFO à 100 Hz ; tambour qui défile, détecteur STA/LTA avec alarme,
  accélération maximale du sol et intensité de Mercalli (Wald et al. 1999), séismes ajoutés à
  `richter.csv`, niveau à bulle, branchement. L'app explique pourquoi un seul capteur ne donne
  pas la magnitude de Richter. Réglages dans `richter.bin`.
- **Becquerel** (compteur Geiger, nouvelle) : module à tube alimenté par la sortie 5 V
  (broche 1, OTG), impulsions sur A7 (broche 2) comptées par une interruption ; coups par
  minute, µSv/h selon le tube (J305 123, M4011 151, SBM-20 et STS-5 175 CPM par µSv/h, ou
  valeur personnalisée), incertitude, clics, LED, alarme, historique (60 s et 2 h), dose
  depuis le début avec des comparaisons, une ligne par minute dans `geiger.csv`. Les broches
  du Flipper sont prévues pour 3,3 V : un pont diviseur (10 kΩ / 20 kΩ) est expliqué pour les
  modules à sortie 5 V. Réglages dans `becquerel.bin`.
- **Uplink** (satellites radioamateurs, nouvelle) : ISS (relais vocal, APRS), SO-50, AO-91,
  PO-101, RS-44, AO-07, FO-29 ; prochains passages au-dessus de la Home zone, pointage de
  l'antenne en direct (azimut, élévation), fréquences de réception et d'émission corrigées de
  l'effet Doppler, arrondies aux canaux FM de 5 kHz avec un bip au changement de canal, trace
  des passages dans le ciel, table des fréquences avec les sous-tons CTCSS. Orbites par SGP4
  (`src/sat.c`) depuis les éléments intégrés (`src/tle_ham.inc`) ou un `tle_ham.txt` plus
  récent sur la carte SD ; vérifié contre PyEphem (vitesse radiale à 5 m/s près, passages à la
  seconde). Réglages dans `uplink.bin`.
- **Sonde Hunter** (ballons-sondes météo, nouvelle, **expérimentale**) : reçoit les
  radiosondes Vaisala RS41 entre 400 et 406 MHz avec le CC1101 du Flipper (préréglage 2-FSK
  4800 bauds du firmware avec un filtre plus étroit, capture asynchrone) ; décodeur
  `src/rs41.c` (recherche de l'en-tête dans les deux polarités, masque XOR, blocs à CRC 0x79,
  0x7C et 0x7B, ECEF vers WGS84) ; écrans Receiver (avec balayage de la bande), Track (cap,
  distance, altitude, montée, dérive), Data, Landing (vent par tranche, altitude
  d'éclatement, prévision de la descente sous parachute) et Setup (ma position = Home zone ou
  saisie, altitude d'éclatement, vitesse de chute, bips de chasse). Testée seulement dans
  l'émulateur : il reste à la valider sur une vraie sonde. Réception seulement. Réglages dans
  `sondehunter.bin`.
- Aide sur le Flipper pour Space Shuttle, Marlin et les dix nouvelles apps : maintenir OK sur
  une entrée du menu explique l'écran (ce qu'il montre, les touches, comment lire le résultat,
  les limites et la précision), puis OK l'ouvre ; une entrée **Guide** présente l'app. Moteur
  commun (`src/help.c`), textes dans `src/help_<appid>.c`.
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
  Icônes de `fap_icon_assets` générées comme fbt ; les fonctions non émulées (NFC,
  infrarouge, émission radio…) se lient, écrivent dans le journal et renvoient 0.
- Deux apps d'exemple, modèles pour démarrer : Hello Flipper (boucle classique) et Widgets
  Tour (ViewDispatcher, SceneManager et tous les modules), compilées aussi par ufbt en CI.
- Matériel simulé dans l'émulateur : nouveaux en-têtes du SDK (`furi_hal_gpio.h`,
  `furi_hal_resources.h` avec les broches `gpio_ext_*`, `furi_hal_i2c.h`, `furi_hal_subghz.h`
  pour la réception, `lib/subghz/devices/cc1101_configs.h`, `power/power_service/power.h`,
  sortie 5 V dans `furi_hal.h`, `FuriStreamBuffer` dans `furi.h`). `runtime/hw.c` : bus I2C
  externe (prise et libération vérifiées, adresses 7 bits décalées, avec un indice quand une
  adresse ne l'est pas), GPIO avec callbacks d'interruption, sortie 5 V, capture asynchrone
  Sub-GHz ; les callbacks d'interruption tournent en « mode interruption », où un appel
  bloquant, un mutex ou un `FURI_LOG` plantent comme sur un Flipper ; le matériel resté
  allumé à la fin de l'app est signalé. Appareils simulés registre par registre : BMP280
  (valeurs brutes inverses exactes de la compensation de la fiche technique, qui suit un
  planeur dans les thermiques), MPU6050 (FIFO, inclinaison, bruit du sol, séismes), tube
  Geiger sur A7 (impulsions de Poisson, seulement avec le 5 V allumé), radiosonde RS41 (lâchée
  d'Uccle, montée à 5 m/s, éclatement à 30 km, dérive dans le courant-jet, trames encodées
  octet par octet, GFSK avec erreurs de bits selon le niveau du signal). Tout est déterministe
  (calculs et hasard maison, `runtime/sim.c`) : natif et WebAssembly donnent la même chose.
  Paramètres réglables dans un quatrième panneau de la page, **Capteurs**, qui apparaît
  quand l'app touche au matériel, par des étapes `sim:CLÉ=VALEUR` dans les exécutions native
  et WebAssembly, et en JavaScript (`app.simParams()`, `app.sim()`, `app.simUsed()`).
- Troisième app d'exemple, Hardware Tour : scanner I2C, interrupteur de la sortie 5 V,
  compteur d'impulsions sur A7 par interruption ; compilée aussi par ufbt en CI.
- Tests des nouvelles apps, lancés par `python3 emulator/build.py --test` (qui lance
  désormais chaque `emulator/tests/*_test.py`) : `squawk_test.py`, `mendeleev_test.py`,
  `liftoff_test.py`, `slingshot_test.py`, `thermal_test.py`, `richter_test.py`,
  `uplink_test.py` et `rs41_test.py`, chacun avec son pilote C. Le test de fumée débranche le
  matériel simulé en cours de route. `tide_test.py` compare les marées de chaque port européen
  (code C) à `tools/tide_model.py` sur 7 jours de 2026 à 2037, changements d'heure compris
  (au pire 0,5 minute et 0,51 cm), lit les formats des tables de la carte SD et vérifie qu'un
  export XLSX reconverti donne sur le Flipper les mêmes marées que le port.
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
  SPDX dans chaque fichier source (`MIT AND CC-BY-4.0` pour `src/tide_ports.inc`, adapté de
  TICON-3).

### Modifié

- Les apps changent de nom et de fichier : la radio quitte Flippywood pour Skywave,
  FW Screensavers devient Afterglow, FW Space & Clock se partage entre Space Shuttle et
  Chronoflip, FW Docking rejoint Space Shuttle, FW Marine devient Marlin.
- Le dossier de données devient `apps_data/flipverse/` ; au premier lancement, les fichiers
  de `apps_data/flippywood/` y sont recopiés.
- Le logo qui rebondit dans Afterglow affiche FLIPVERSE.
- Marlin : les heures de marée sont celles du port, heure d'été comprise (heure du
  Royaume-Uni pour le Royaume-Uni et le Portugal, heure d'Europe centrale ailleurs), et non
  plus celles de la Home zone ; la lune et le soleil gardent la Home zone.
- Marlin : Dunkerque, Calais et Boulogne ne donnent plus seulement l'heure de la pleine mer,
  mais une prédiction complète avec les hauteurs. Gravelines, petit port, quitte la liste des
  marées (il reste dans Course & distance).
- Dépôt réorganisé : le code dans `src/`, les icônes dans `icons/`, les fichiers de la carte
  SD (`tle.txt`, exemple de `terminal.txt`) dans `data/`. Chaque fichier source commence par
  un en-tête uniforme : nom, apps qui l'utilisent, rôle, licence.
- README réécrit pour l'écosystème, avec une partie développement, en anglais
  (`README.md`) et en français (`README.fr.md`).
- Le dépôt GitHub s'appelle désormais `dafreshtouch/flipverse` (les anciens liens
  `flippywood` redirigent).
- Mise à jour hebdomadaire des TLE : une seule release `data` remise à jour chaque lundi, au
  lieu d'une nouvelle release par semaine.
- Moteur commun : chaque app a ses crochets `app_init` et `app_exit` ; en quittant, le
  matériel est coupé et les réglages en attente sont enregistrés. Les nouvelles apps gardent
  leurs réglages dans leur propre fichier (`prefs_open`, `prefs_touch`, `prefs_background`,
  `prefs_flush` dans `src/tools.c`). Nouveaux services : `hh_append_data_file`,
  `hh_read_data_lines`, `hh_list_data_dir` (liste un sous-dossier des données), `hh_click`,
  la LED blanche (`HhLedWhite`), et `src/hw.c` pour l'I2C et la sortie 5 V.
- `tools/update_tle.py` met aussi à jour les satellites radioamateurs d'Uplink :
  `data/tle_ham.txt` et `src/tle_ham.inc`, depuis le `nasabare.txt` de l'AMSAT (le groupe
  amateur de CelesTrak en secours) ; le workflow hebdomadaire les enregistre et publie
  `tle_ham.txt` dans la release `data`.

### Corrigé

- Becquerel faisait planter le Flipper dès l'ouverture de Counter, History, Dose ou Wiring
  (`furi_check failed`) : A7 partage la ligne d'interruption 7 avec l'UART RX (broche 14)
  qu'écoute le service Expansion du firmware, actif par défaut. Becquerel, comme l'exemple
  Hardware Tour, met désormais ce service en pause pendant le comptage
  (`hw_expansion_pause` / `hw_expansion_resume` dans `src/hw.c`) et le relance en quittant.
  L'émulateur partage les lignes EXTI comme le STM32, réserve celles du firmware (boutons,
  service Expansion) et reproduit ce plantage, pour que les tests l'attrapent.

[Non publié]: https://github.com/dafreshtouch/flipverse/compare/v0.10.0...HEAD
[0.10.0]: https://github.com/dafreshtouch/flipverse/compare/v0.9.0...v0.10.0
[0.9.0]: https://github.com/dafreshtouch/flipverse/releases/tag/v0.9.0
