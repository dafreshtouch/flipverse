# Flipverse

[English](README.md) · **Français**

[![Build](https://github.com/dafreshtouch/flipverse/actions/workflows/build.yml/badge.svg?branch=main)](https://github.com/dafreshtouch/flipverse/actions/workflows/build.yml)
[![Version](https://img.shields.io/badge/version-0.10.0-ff8c28)](CHANGELOG.md)
[![Licence MIT](https://img.shields.io/badge/licence-MIT-1b130b)](LICENSE)
![Flipper Zero](https://img.shields.io/badge/Flipper%20Zero-officiel%20%7C%20Unleashed%20%7C%20Momentum-1b130b)

**Flipverse** est un écosystème de 18 apps pour Flipper Zero : chaque app a son domaine et un
nom qui dit ce qu'elle fait. Le cinéma avec **Flippywood**, la radio avec **Skywave**,
l'espace avec **Space Shuttle**, la mer avec **Marlin**, le ciel et la navigation
astronomique avec **Sextant**, les écrans de veille avec **Afterglow**, les horloges avec
**Chronoflip**, l'électronique avec **Ohm Sweet Ohm**, le calculateur de vol des pilotes avec
**Squawk**, la chimie avec **Mendeleev**, la fusée modèle réduit avec **Liftoff**, les
satellites radioamateurs avec **Uplink** et les ballons-sondes météo avec **Sonde Hunter**.
Deux jeux, **Touchdown** (poser un avion) et **Slingshot** (l'assistance gravitationnelle),
et trois instruments à brancher sur le connecteur GPIO : un variomètre (**Thermal**), un
sismographe (**Richter**) et un compteur Geiger (**Becquerel**). Tout est dessiné en 1 bit,
128 × 64, et calculé sur le Flipper, sans internet.

Les apps s'installent ensemble ou une par une, se rangent dans le même dossier
(`Apps > Flipverse`) et partagent leurs réglages. Pour les essayer sans Flipper,
l'**émulateur** fait tourner leur vrai code dans un navigateur, et il fait aussi tourner
**ta propre app Flipper** (voir [Émulateur](#émulateur)).

## Sommaire

- [Les apps](#les-apps) · [Installation](#installation) · [Réglages et carte SD](#réglages-et-carte-sd) · [Commandes](#commandes)
- Apps en détail : [Flippywood](#flippywood) · [Skywave](#skywave) ·
  [Space Shuttle](#space-shuttle) · [Marlin](#marlin) · [Sextant](#sextant) ·
  [Afterglow](#afterglow) · [Chronoflip](#chronoflip) · [Ohm Sweet Ohm](#ohm-sweet-ohm) ·
  [Squawk](#squawk) · [Mendeleev](#mendeleev) · [Liftoff](#liftoff) · [Touchdown](#touchdown) ·
  [Slingshot](#slingshot) · [Thermal](#thermal) · [Richter](#richter) ·
  [Becquerel](#becquerel) · [Uplink](#uplink) · [Sonde Hunter](#sonde-hunter)
- [Matériel](#matériel) : les modules à brancher pour Thermal, Richter et Becquerel
- [Grand écran : le Deck](#grand-écran--le-deck) : un boîtier ESP32 avec un écran 3,5" et des
  boutons, pour toutes les apps
- [Développement](#développement) : [dépôt](#organisation-du-dépôt) ·
  [code](#organisation-du-code) · [compilation](#compiler) · [émulateur](#émulateur) ·
  [versions et releases](#versions-et-releases) · [mises à jour automatiques](#mises-à-jour-automatiques)
- [Dépannage](#dépannage) · [Licence et crédits](#licence-et-crédits)

## Les apps

Chaque app s'en tient à son domaine, pour rester légère en mémoire et qu'on installe
seulement ce qui sert. Elles partagent le même moteur, les mêmes réglages et la même version
(voir [CHANGELOG.md](CHANGELOG.md)).

| App | Domaine | Fichier | Contenu | .fap |
| --- | --- | --- | --- | --- |
| **Flippywood** | Cinéma | `flippywood.fap` | Faux écrans de film, démarrages rétro, clap numérique, timelapse, filtre ND, profondeur de champ, golden hour | 52 Ko |
| **Skywave** | Radio | `skywave.fap` | 30 stations ondes courtes mythiques : récepteur, décodeur, horaires, fiches | 57 Ko |
| **Space Shuttle** | Espace | `space_shuttle.fap` | Traceur ISS et passages, planètes, heure de Mars, Voyager, lune, globe, jeu d'amarrage | 90 Ko |
| **Marlin** | Mer | `marlin.fap` | Marées de 82 ports, de la Belgique à la Méditerranée et au Royaume-Uni, tes propres tables de marée, profondeur, vives-eaux, cap et distance, cap à suivre, portée des feux, mouillage, Beaufort, lune, soleil | 104 Ko |
| **Sextant** | Ciel | `sextant.fap` | 57 étoiles de navigation et Polaris avec carte du ciel, latitude par la méridienne, horloge astro, étoiles filantes, lune | 48 Ko |
| **Afterglow** | Écrans de veille | `afterglow.fap` | 15 écrans de veille rétro, démoscène et spatiaux | 46 Ko |
| **Chronoflip** | Horloges | `chronoflip.fap` | Horloges binaire, Nixie, à palettes, analogique, chronomètre, Pomodoro, calendrier, lune, soleil | 37 Ko |
| **Ohm Sweet Ohm** | Électronique | `ohm_sweet_ohm.fap` | Code couleur des résistances, résistance de LED, pont diviseur, NE555, bases | 28 Ko |
| **Squawk** | Aviation | `squawk.fap` | Calculateur de vol des pilotes (E6B) : triangle des vitesses dessiné, vent de travers, altitude-pression et altitude-densité, vitesse vraie, carburant, atmosphère standard ; alphabet OACI avec le morse, codes transpondeur, signaux lumineux de la tour sur la LED | 51 Ko |
| **Mendeleev** | Chimie | `mendeleev.fap` | Les 118 éléments sur un seul écran avec une fiche pour chacun, masse molaire avec des formules toutes faites, constantes CODATA 2022, convertisseur d'unités | 46 Ko |
| **Liftoff** | Fusée modèle réduit | `liftoff.fap` | 13 moteurs certifiés Estes et AeroTech avec leur courbe de poussée, simulateur d'apogée avec retard d'éjection, taille du parachute, distances de sécurité de la NAR, compte à rebours | 34 Ko |
| **Touchdown** | Jeu d'atterrissage | `touchdown.fap` | Approche finale vue du cockpit : piste en perspective, PAPI à l'écran et sur la LED, 4 niveaux, arrondi au palonnier, note sur 1000 | 31 Ko |
| **Slingshot** | Jeu de réflexion | `slingshot.fap` | 12 niveaux d'assistance gravitationnelle : planètes fixes ou en orbite, visée en pointillés, poussées, trois étoiles par niveau | 29 Ko |
| **Thermal** | Variomètre | `thermal.fap` | Capteur de pression BMP280 sur le GPIO : bips de montée, altitude, moyenne de la thermique, graphique sur 2 minutes, journal de vol CSV | 33 Ko |
| **Richter** | Sismographe | `richter.fap` | Accéléromètre MPU6050 sur le GPIO : tambour qui défile, détecteur STA/LTA avec alarme, accélération maximale et intensité de Mercalli, journal des séismes, niveau à bulle | 31 Ko |
| **Becquerel** | Compteur Geiger | `becquerel.fap` | Module à tube Geiger sur le GPIO : coups par minute, µSv/h, clics et LED, alarme, historique, dose depuis le début, journal minute par minute | 28 Ko |
| **Uplink** | Satellites radioamateurs | `uplink.fap` | ISS, SO-50, AO-91, PO-101, RS-44, AO-07, FO-29 : prochains passages, pointage de l'antenne, fréquences corrigées de l'effet Doppler, trace des passages dans le ciel, table des fréquences | 55 Ko |
| **Sonde Hunter** | Ballons-sondes | `sonde_hunter.fap` | **Expérimental.** Reçoit les radiosondes RS41 (400 à 406 MHz) avec la radio intégrée : cap et distance, vent par tranche d'altitude, point de chute prévu | 39 Ko |

La dernière colonne donne la taille du fichier compilé pour Momentum. Des captures d'écran
et une fiche par app (pour la charte graphique et la promo) sont dans
[docs/APPS.md](docs/APPS.md) et [docs/screens/](docs/screens/).

## Installation

Chaque release est compilée trois fois, une par firmware : un `.fap` ne se lance que sur un
firmware de la même version d'API que celui pour lequel il a été compilé, et les firmwares
n'en sont pas tous au même point (en décembre 2026, Momentum est à l'API 87, le firmware
officiel et Unleashed à l'API 88). Repère d'abord ton firmware : sa version s'affiche dans
l'application mobile Flipper, dans qFlipper, ou sur le Flipper dans `Settings > About`. Une
version qui commence par `mntm-` est Momentum, par `unlshd-` Unleashed, un simple numéro comme
`1.3.4` le firmware officiel.

| Firmware | Tout l'écosystème | Une app |
| --- | --- | --- |
| Officiel | `flipverse-X.Y.Z-official-sd-card.zip` | `<app>-official.fap` |
| Unleashed | `flipverse-X.Y.Z-unleashed-sd-card.zip` | `<app>-unleashed.fap` |
| Momentum | `flipverse-X.Y.Z-momentum-sd-card.zip` | `<app>-momentum.fap` |

Les notes de release donnent la version d'API de chaque build.

**Tout l'écosystème** : télécharge le pack carte SD de ton firmware dans la
[dernière release](https://github.com/dafreshtouch/flipverse/releases/latest) et décompresse-le à la racine de la carte SD du
Flipper, en remplaçant les fichiers existants. Il contient `apps/Flipverse/` (les dix-huit apps), `apps_data/flipverse/tle.txt`
(les orbites à jour pour Space Shuttle), `apps_data/flipverse/tle_ham.txt` (les orbites à
jour pour Uplink) et `apps_data/flipverse/tides/README.txt` (comment ajouter tes propres
tables de marée à Marlin).

**Une app** : télécharge seulement son `.fap` pour ton firmware dans la release (par exemple
`space_shuttle-momentum.fap`) et copie-le dans `SD Card/apps/Flipverse/` (application mobile
Flipper en Bluetooth, qFlipper, ou lecteur de carte SD). Tu peux le renommer
`space_shuttle.fap` ; supprime d'abord une éventuelle ancienne copie de la même app, pour
qu'elle n'apparaisse pas deux fois.

Les apps apparaissent dans `Apps > Flipverse`. Les builds du dernier commit, pour chaque
firmware, sont aussi dans l'onglet **Actions** du dépôt (dernier run de *Build*, section
*Artifacts*, par exemple `flipverse-flipverse-momentum-api87.1`).

Si le Flipper affiche une erreur de version d'API au lancement, le `.fap` ne correspond pas au
firmware : prends la build de ton firmware, mets le firmware à jour s'il est plus ancien que
la release, ou [recompile](#compiler) pour lui. Les autres firmwares (dérivés de l'un des
trois) prennent en général la build du firmware qu'ils suivent, tant que la version d'API est
la même.

## Réglages et carte SD

Réglages dans le menu de chaque app : **Sound** (bips et vibreur, à couper pendant une prise
son), **Theme** (Dark = texte allumé sur écran éteint, Light = l'inverse), **Big screen** (voir
[Grand écran : le Deck](#grand-écran--le-deck)) et **Home zone** (la
ville où se trouve le Flipper, voir [Horloge binaire et fuseaux
horaires](#horloge-binaire-et-fuseaux-horaires) ; seulement dans les apps qui s'en servent :
Flippywood, Skywave, Space Shuttle, Marlin, Sextant, Chronoflip, Uplink et Sonde Hunter). Les
réglages sont **partagés par toutes les apps** : la ville choisie dans l'une vaut pour les
autres. Les valeurs saisies dans les apps plus récentes (de Squawk à Sonde Hunter) sont
gardées dans un fichier par app.

Le rétroéclairage reste allumé tant que l'app est ouverte.

Tous les fichiers sont dans `SD Card/apps_data/flipverse/` :

| Fichier | Rôle | Créé par |
| --- | --- | --- |
| `settings.bin` | Son, thème, grand écran, Home zone, réglages du compte à rebours, du Pomodoro et de l'horloge binaire | Les apps, à la fermeture |
| `marine.bin` | Réglages de Marlin : port, niveau de référence, tirant d'eau, sonde, pied de pilote, déclinaison, trajet et vitesse | Marlin |
| `tools.bin` | Numéros du clap, méridienne et valeurs des outils de Flippywood, d'Ohm Sweet Ohm et de la navigation de Marlin | Flippywood, Ohm Sweet Ohm, Sextant, Marlin |
| `terminal.txt` | Texte personnalisé du Hacker terminal (facultatif) | Toi, voir [Movie props](#movie-props) |
| `tle.txt` | Éléments orbitaux à jour pour Space Shuttle (facultatif) | Toi, le pack SD ou la [mise à jour hebdomadaire](#mises-à-jour-automatiques) |
| `squawk.bin`, `mendeleev.bin`, `liftoff.bin`, `touchdown.bin`, `slingshot.bin`, `thermal.bin`, `richter.bin`, `becquerel.bin`, `uplink.bin`, `sondehunter.bin` | Réglages des apps plus récentes, un fichier chacune : valeurs des calculateurs, meilleurs scores, étoiles, réglages des capteurs, tube, position | Chaque app, une seconde après un changement et à la fermeture |
| `tle_ham.txt` | Éléments orbitaux à jour pour Uplink (facultatif) | Toi, le pack SD ou la [mise à jour hebdomadaire](#mises-à-jour-automatiques) |
| `thermal_AAAAMMJJ_HHMM.csv` | Journal de vol de Thermal, une ligne par seconde : heure, altitude, vitesse verticale, pression, température | Thermal, **Flight log** |
| `richter.csv` | Séismes détectés par Richter : heure de début, secondes, mg, Hz, intensité | Richter |
| `geiger.csv` | Comptage de Becquerel, une ligne par minute : date, coups par minute, µSv/h | Becquerel |
| `tides/*.csv` | Tes propres tables de marée pour Marlin (facultatif), 12 au plus ; `tides/README.txt` explique leur format | Toi (voir [Tes propres tables de marée](#tes-propres-tables-de-marée)) ou `tools/tides.py` ; `README.txt` vient avec le pack SD |

Avant Flipverse (version 0.8), ce dossier s'appelait `apps_data/flippywood/`. Au premier
lancement, les apps recopient ses fichiers dans `apps_data/flipverse/`, sans rien écraser ;
l'ancien dossier peut ensuite être supprimé.

## Commandes

| Écran | Touches |
| --- | --- |
| Partout | **Retour** : revenir au menu (quitter depuis le menu principal) |
| Menu de Space Shuttle, Marlin, Squawk, Mendeleev, Liftoff, Touchdown, Slingshot, Thermal, Richter, Becquerel, Uplink et Sonde Hunter | **Maintenir OK** sur une entrée : son guide, ce que montre l'écran et comment s'en servir (**Haut / Bas** défilement, **Gauche / Droite** page, **OK** ouvre l'écran). L'entrée **Guide** explique l'app |
| Hacker terminal | **OK** : auto / manuel. Auto : **Haut / Bas** = vitesse. Manuel : chaque appui sur une flèche tape du texte, l'acteur peut marteler les touches |
| Access granted / denied, Download bar | **OK** : rejouer |
| Countdown | Réglage : **Haut / Bas** = 10 s, **Gauche / Droite** = 1 min, **OK** = lancer. Ensuite **OK** = pause, puis retour au réglage à la fin |
| Boot simulator | **OK** : rejouer la séquence |
| Starfield, Fire, Tunnel, Plasma | **Haut / Bas** : vitesse ou hauteur des flammes |
| Game of life | **Haut** : lâcher un planeur. **OK** : nouvelle population |
| Autres écrans de veille | **OK** : relancer |
| Binary clock | **Gauche / Droite** : changer de ville. **OK** : vue une ville / vue monde |
| Stopwatch | **OK** : marche / arrêt. **Bas** : tour (en marche) ou remise à zéro (à l'arrêt) |
| Pomodoro | Avant de lancer : **Haut / Bas** = durée de concentration (par 5 min). **OK** : lancer / pause. **Droite** : phase suivante. **Bas** : tout remettre à zéro |
| Calendar | **Gauche / Droite** : mois. **Haut / Bas** : année. **OK** : aujourd'hui |
| Moon phase | **Gauche / Droite** : jour. **Haut / Bas** : semaine. **OK** : aujourd'hui |
| Sun & golden hour | **Gauche / Droite** : jour. **Haut / Bas** : ville. **OK** : aujourd'hui, ville d'origine |
| Eclipses | **Haut / Bas** : éclipse. **OK** : sa fiche, puis retour à la liste. Sur une fiche, **Gauche / Droite** : précédente, suivante |
| Moon tracker | **Haut / Bas** : ciel ou distance. **Gauche / Droite** : jour. **OK** : aujourd'hui |
| Orbit, Hohmann transfer, Rocket equation | **Haut / Bas** ou **OK** : champ. **Gauche / Droite** : valeur, maintenir pour aller plus vite |
| ISS tracker | **Gauche / Droite** : satellite. **Haut / Bas** : carte → données → passages → ciel → globe. **OK** : zoom ×2 (carte), passage suivant (passages, ciel), centrer sur la Home zone ou sur le satellite (globe) |
| Planets | **Haut / Bas** : système solaire / ciel de ce soir. **Gauche / Droite** : avancer ou reculer dans le temps (maintenir pour défiler). **OK** : planètes intérieures / extérieures, ou retour à aujourd'hui |
| Voyager | **Gauche / Droite / OK** : Voyager 1 ou 2 |
| Rocket launch, Docking | **OK** : recommencer |
| Hyperspace | **OK** : sauter tout de suite |
| Starship | **Flèches** : faire tourner le vaisseau. **OK** : facettes / fil de fer |
| Star finder | **Haut / Bas** : étoile. **OK** : liste / carte du ciel |
| Tide port (Marlin) | **Haut / Bas** : se déplacer. **Droite** ou **OK** sur une région : ses ports. **Gauche** : retour aux régions. **OK** sur un port : le choisir et ouvrir sa Tide table |
| Noon sight, outils de navigation et d'électronique | **Haut / Bas** : champ. **Gauche / Droite** : valeur (maintenir pour aller plus vite) |
| Meteor showers | **Gauche / Droite** : essaim. **OK** : le prochain |
| Shortwave radio | **Gauche / Droite** : station précédente / suivante. **OK** : couper / remettre le son. **Bas** : récepteur → décodeur → horaires → fiche ; dans les horaires et la fiche, **Haut / Bas** font défiler le texte, puis passent à la vue voisine |
| Calculateurs de Squawk, Liftoff et Mendeleev | **Haut / Bas** : champ. **Gauche / Droite** : valeur (maintenir pour aller plus vite). **OK** : le dessin (Wind triangle), la courbe d'altitude (Apogee & delay) |
| Standard atmosphere | **Haut / Bas** ou **Gauche / Droite** : altitude, par 500 ft (maintenir : 5000 ft) |
| ICAO alphabet | **Gauche / Droite** ou **Haut / Bas** : lettre, puis les chiffres. **OK** : jouer le morse sur le buzzer et la LED verte |
| Transponder codes | **Gauche / Droite** : chiffre. **Haut / Bas** : le changer (0 à 7). **OK** : IDENT |
| Light signals | **Haut / Bas** : signal |
| Periodic table | **Flèches** : se déplacer. **OK** : la fiche de l'élément ; sur la fiche, **Gauche / Droite** : élément précédent / suivant, **OK** : retour au tableau |
| Molar mass | **Gauche / Droite** : se déplacer sur la ligne (formules toutes faites, chaque élément, la masse). **Haut / Bas** : changer la formule, le nombre d'atomes (0 retire l'élément) ou la masse. **OK** : choisir un autre élément dans le tableau, ou en ajouter un (sur **+**) |
| Constants, Frequencies (Uplink) | **Haut / Bas** : défilement |
| Motors | **Gauche / Droite** ou **Haut / Bas** : moteur |
| Range safety | **Gauche / Droite** : classe de moteur |
| Countdown de Liftoff | **Haut / Bas** : secondes. **OK** : lancer, **OK** à nouveau pour interrompre |
| Touchdown | **Bas** : tirer (le nez monte). **Haut** : pousser (le nez descend). **Gauche / Droite** : incliner, puis palonnier sous 30 ft. **OK** : remise des gaz ; après l'atterrissage, recommencer |
| Slingshot | Grille des niveaux : **flèches** et **OK**. Visée : **Gauche / Droite** tournent le lanceur (maintenir : plus vite), **Haut / Bas** la puissance, **OK** lance. En vol : **OK** donne une poussée. À la fin : **OK** = niveau suivant, ou nouvel essai |
| Setup (Thermal, Sonde Hunter), Detector (Richter), Tube & alarm (Becquerel) | **Haut / Bas** (ou **OK**) : champ. **Gauche / Droite** : valeur |
| Vario et Graph (Thermal), Drum, Detector et Level (Richter), Counter (Becquerel) | Sans capteur (pour Becquerel : avant la première impulsion), **OK** ouvre l'écran Wiring |
| Wiring (Thermal, Richter) | **OK** : chercher le capteur tout de suite |
| Flight log | **OK** : lancer / arrêter l'enregistrement |
| Drum | **Gauche / Droite** ou **OK** : axe X, Y, Z ou les trois. **Haut / Bas** : échelle fixe (**Bas** jusqu'au bout : échelle automatique) |
| Events | **Haut / Bas** : séisme |
| History (Becquerel) | **OK** : dernière minute / deux dernières heures |
| Satellites (Uplink) | **Haut / Bas** : satellite. **OK** : Live |
| Live: Doppler & antenna | **Gauche / Droite** : satellite. **OK** : fréquences exactes / canaux de 5 kHz |
| Passes (Uplink) | **Haut / Bas** : passage. **Gauche / Droite** : satellite |
| Receiver (Sonde Hunter) | **Gauche / Droite** : 10 kHz (maintenir : plus vite). **Haut / Bas** : 1 MHz. **OK** : balayer de 400 à 406 MHz, puis **OK** à nouveau se cale sur le signal le plus fort |

## Flippywood

`flippywood.fap` : le cinéma. Des écrans qui passent bien en plan serré, des démarrages de
vieilles machines, et les outils du plateau.

### Movie props

Des écrans qui passent bien en plan serré : terminal de piratage qui tape tout seul (ou au
rythme où l'acteur martèle les touches), ACCESS GRANTED, ACCESS DENIED, compte à rebours et
barre de téléchargement. Les textes sont en anglais, par convention de cinéma.

**Texte du terminal personnalisé.** Pour coller au scénario d'un film, crée le fichier
`SD Card/apps_data/flipverse/terminal.txt` : une ligne de texte par ligne, 21 caractères
maximum, 32 lignes maximum, sans accents. Le terminal les tape dans l'ordre, en boucle.
Exemple : [data/terminal_example.txt](data/terminal_example.txt).

### Boot simulator

Le démarrage de machines imaginaires : PC BIOS avec test mémoire, invite DOS, ordinateur
8 bits en BASIC, console Unix, puis un bureau des années 90. **OK** rejoue la séquence.

### On set

Sauf mention contraire, dans ces outils : **Haut / Bas** choisit le champ, **Gauche / Droite** change la valeur (maintenir pour défiler). Les choix sont mémorisés sur la carte SD, dans `tools.bin`.

- **Slate** : un clap numérique. En haut, la bobine (ROLL), la séquence (SCENE), la prise
  (TAKE) et la cadence ; au centre, le timecode à l'heure du jour, en 23,976, 24, 25,
  29,97 drop frame ou 30 images par seconde. **Gauche / Droite** : champ. **Haut / Bas** :
  valeur (une nouvelle séquence repart à la prise 1). **OK** : clap, avec un bip de 1 kHz,
  l'écran allumé pendant trois images et la LED verte, puis le timecode du clap affiché
  2 secondes. **OK long** : prise suivante.
  Le timecode vient de l'horloge du Flipper, à une ou deux images près : il ne se cale pas
  sur un enregistreur. Pour synchroniser l'image et le son, on se sert du bip et de l'éclair
  comme d'un clap classique ; avec **Sound** coupé, il reste l'éclair.
- **Timelapse** : pour la durée de l'événement (1 min à 24 h), la durée du clip (5 s à
  2 min) et la cadence (24, 25 ou 30 i/s), l'intervalle entre deux photos et leur nombre ;
  l'accélération est en haut à droite. **OK** lance un minuteur qui bipe et allume la LED à
  chaque photo, avec la progression. Il s'arrête si on quitte l'écran.
- **ND filter** : le temps de pose avec un filtre gris neutre (ND2 à ND64000, soit 1 à 16
  diaphragmes), à partir de la vitesse mesurée sans filtre. **OK** lance le compte à rebours
  de la pose (à partir d'une seconde) : LED rouge pendant la pose, un bip à chacune des
  trois dernières secondes, puis un bip long et le vibreur.
- **Depth of field** : zone de netteté, profondeur de champ et distance hyperfocale, selon
  le capteur (plein format, APS-C, Super 35, Micro 4/3, 1 pouce), la focale (8 à 600 mm),
  l'ouverture (f/1.2 à f/22) et la distance de mise au point (30 cm à 100 m). L'échelle du bas
  montre la zone nette de 25 cm à l'infini. Cercles de confusion : 30, 20, 25, 15 et 11 µm.
- **Sun & golden hour** : lever et coucher du soleil, golden hour et heure bleue, le même
  écran que dans [Chronoflip](#horloges-et-outils).

## Skywave

`skywave.fap` : la radio. Une petite encyclopédie des signaux radio célèbres, présentée comme un récepteur de
radioamateur. **Le Flipper ne capte pas ces fréquences** (son module radio couvre
300 à 928 MHz) : les sons et le décodeur sont des simulations, fidèles au format de chaque
station. Pour les écouter pour de vrai, un WebSDR comme `websdr.ewi.utwente.nl` couvre
0 à 29 MHz depuis un navigateur.

Quatre vues par station :

- **Récepteur** : fréquence (VFO), bande et longueur d'onde, mode (USB, AM, CW, FM…),
  S-mètre et waterfall animés au rythme du signal simulé. L'étiquette en haut à droite donne
  l'état en direct : `TX NOW` (émission en cours selon la grille), `IN 2H13` (prochaine
  émission dans moins de 24 h), `NEXT TUE`, `IRREG` (actif sans horaire fixe), `ON AIR`
  (en continu), `ARCHIVE`, `DORMANT` ou `EVENTS`.
- **Décodeur** : l'enveloppe du signal et ce qui « se dit » (groupes de chiffres, Morse
  décodé, bulletin météo d'exemple…). Mention SIM : tout est simulé.
- **Horaires** : la prochaine émission (ou celle en cours) en UTC et à l'heure de ta
  **Home zone**, le compte à rebours, la fréquence, puis la grille complète : jours, heure
  UTC, heure locale (`+1` = le lendemain), fréquence. Pour les stations sans grille fixe,
  les créneaux et fréquences relevés récemment.
- **Fiche** : fréquences, mode, origine, période d'activité et description.

| Catégorie | Stations |
| --- | --- |
| Russian markers | UVB-76 « The Buzzer », The Pip, The Squeaky Wheel |
| Numbers stations | Lincolnshire Poacher, Cherry Ripe, Swedish Rhapsody, E06 English Man, E07 English Man 000, V07 Spanish Lady, S06 Russian Man, E11 Oblique, S11a Cherta, M12, M14, M01 (Morse), V13 New Star (Taïwan), V28 The Parrot (Corée du Nord), V32 (persan, 2026), HM01 et V02a Atencion (Cuba), E10 NATO Alphabet (Israël) |
| Time signals | DCF77, WWV, CHU (Canada) |
| Ham & utility | Balises NCDXF/IARU, ISS (ARISS), Shannon VOLMET, HFGCS (US Air Force) |
| Cold War legends | Russian Woodpecker (radar Duga), SAQ Grimeton |

### Horaires des stations

Les grilles viennent des relevés d'octobre 2026 publiés dans la lettre *Numbers & Oddities*
n° 349 (d'après Priyom et les écouteurs). Les jours et les heures sont assez stables, mais
les stations russes changent de fréquence chaque mois ou presque : la fréquence affichée
est la dernière relevée. Un créneau russe comprend souvent trois émissions identiques à
20 minutes d'intervalle, chacune sur sa propre fréquence ; le récepteur change de fréquence
tout seul entre deux émissions.

Pour mettre une grille à jour, modifie les tableaux `sched_…` en haut de `src/radio.c` : chaque
ligne donne les jours (`MON | THU`, `WEEKDAYS`, `DAILY`…), l'heure UTC de la première
émission (`HM(15, 0)`) et jusqu'à trois fréquences en kHz.

Quatre stations tournent **en temps réel** à partir de l'horloge du Flipper (mention LIVE SIM) :

- **DCF77** : le vrai code horaire de la minute en cours (heure légale allemande de la minute
  suivante, bits de parité compris), bit par bit, avec la seconde en cours.
- **WWV** : les tops de chaque seconde, la tonalité de minute (et d'heure), l'annonce de l'heure UTC.
- **CHU** : impulsions de 300 ms, silences des secondes 29 et 51 à 59, top de minute (0,5 s)
  et d'heure (1 s, puis 9 s de silence), code FSK des secondes 31 à 39, annonce bilingue.
- **Balises NCDXF** : la balise réellement en émission sur 14,100 MHz à cet instant
  (cycle de 3 minutes), son indicatif en Morse puis les quatre traits de 100 W à 0,1 W.

Les mélodies d'indicatif (Lincolnshire Poacher, Cherry Ripe) sont des airs du domaine public ;
le carillon de New Star est un air original. Les messages simulés (groupes, EAM, Skyking)
sont inventés.
Les sons des marqueurs russes sont des évocations : rythme fidèle, timbre approximatif.

## Space Shuttle

`space_shuttle.fap` : l'espace. Tout est calculé sur le Flipper, sans internet, à partir de
l'horloge et de la **Home zone**. Chaque écran s'explique sur le Flipper : maintenir **OK** sur
son entrée du menu, ou ouvrir **Guide** (textes en anglais, comme l'interface).

### ISS tracker

Position en direct de l'ISS, de la station chinoise Tiangong et du télescope Hubble, calculée
avec SGP4, le modèle utilisé par le NORAD et les sites de suivi. Vérifié contre la
bibliothèque de référence : écart de quelques mètres sur la position, et ±1 s sur les heures
de passage.

- **Carte** : la trace au sol (pointillés fins : l'orbite passée ; trait plein : l'orbite à
  venir au soleil ; tirets : dans l'ombre de la Terre), la zone d'où le satellite est
  au-dessus de l'horizon, le terminateur jour / nuit, ta ville. Le symbole en bas à droite
  dit si le satellite est éclairé par le Soleil. **OK** zoome ×2 autour du satellite.
- **Données** : latitude, longitude, altitude, vitesse, ce qu'il survole (ville proche ou
  océan), numéro d'orbite, période, élévation et azimut vus de ta ville, âge des éléments.
- **Passages** : les 8 prochains passages au-dessus de ta ville (sur 3 jours), à l'heure
  locale : jour, heure de lever, élévation maximale, direction d'arrivée et de départ, durée.
  `*` = visible à l'œil nu : satellite éclairé, ciel noir (Soleil sous −6°), à plus de 10°
  de hauteur. Un bip, une vibration et la LED verte préviennent une minute avant un passage visible
  si l'écran est ouvert.
- **Ciel** : le passage choisi sur une carte du ciel (horizon en cercle, nord en haut, zénith
  au centre), heures de lever, maximum et coucher, compte à rebours, puis la position en
  direct pendant le passage.
- **Globe** : la Terre vue de l'espace, centrée sur le satellite ou sur ta ville, avec le
  jour et la nuit réels.

Les éléments orbitaux (TLE) intégrés datent du **30 novembre 2026**. La précision baisse avec
le temps (quelques kilomètres par jour, davantage après une manœuvre de l'ISS) : l'écran
Données affiche leur âge et « UPDATE » après deux semaines. Pour les mettre à jour, ou suivre
d'autres satellites, crée le fichier `SD Card/apps_data/flipverse/tle.txt` et colle-y des
TLE au format CelesTrak (nom sur une ligne, puis les lignes 1 et 2), par exemple depuis
`celestrak.org/NORAD/elements/gp.php?CATNR=25544&FORMAT=TLE` pour l'ISS. Jusqu'à 5
satellites ; un TLE plus récent qu'un satellite intégré le remplace. Seules les orbites de
moins de 225 minutes sont gérées (pas les satellites géostationnaires ni GPS).

### Planets

- **Système solaire** vu de dessus, positions du jour (planètes intérieures ou extérieures),
  avec la distance de chaque planète à la Terre et le temps que met la lumière. Les flèches
  font avancer ou reculer le temps.
- **Ce soir** : Mercure, Vénus, Mars, Jupiter et Saturne, leur hauteur et direction
  maintenant, et le meilleur moment pour les voir pendant la nuit qui vient.

Éléments orbitaux du JPL (Standish), précision de quelques minutes d'arc.

### Mars clock

L'heure martienne (MTC, comme l'horloge Mars24 de la NASA), le numéro de sol, l'année
martienne et la saison (Ls), le sol de mission et l'heure locale des rovers Curiosity et
Perseverance, et le délai d'une liaison radio Terre-Mars. Vérifié sur les sols publiés par
la NASA.

### Voyager

La distance de Voyager 1 ou 2 à la Terre, qui défile en direct au kilomètre, le temps que met
leur signal à nous parvenir (Voyager 1 a passé un jour-lumière le 18 novembre 2026), la
distance au Soleil, et l'heure d'arrivée d'une commande envoyée maintenant. Modèle calé sur
les distances publiées par la NASA, à environ 0,1 % près.

### Moon phase et Earth globe

La phase de lune, comme dans [Chronoflip](#horloges-et-outils). La Terre tourne, éclairée comme en ce moment, avec la position réelle de l'ISS et son orbite.

### Eclipses

Les 16 prochaines éclipses de Soleil et de Lune, trouvées lunaison par lunaison sur le
Flipper, avec ce qu'on en voit depuis la **Home zone** : la part du Soleil cachée, ou si la
Lune est levée. **OK** ouvre la fiche d'une éclipse : pour une éclipse de Soleil, le Soleil
et la Lune dessinés au maximum tels qu'on les voit, le type à l'échelle du globe (totale,
annulaire, hybride, partielle), l'heure du maximum ici, la part cachée, le début et la fin,
la hauteur du Soleil et le lieu où l'éclipse culmine ; pour une éclipse de Lune, la Lune qui
traverse l'ombre de la Terre, sa grandeur, les heures de la phase principale, la hauteur de
la Lune ici et le lieu où elle est au zénith.

La Lune et le Soleil viennent d'une théorie lunaire (Meeus, chapitre 47) dont les quelque 200 termes
sont ajustés sur PyEphem par `tools/gen_moon.py` : environ 3" pour la Lune et 2" pour le
Soleil. Vérifié par `emulator/tests/moon_test.py` : toutes les éclipses de 2024 à 2030
correspondent au catalogue de la NASA (type, grandeur à 0,025 près, heure à quelques minutes
près), et ce que Bruxelles voit de chaque éclipse de Soleil correspond à PyEphem à 90 s et
0,012 de grandeur près. Ne jamais regarder le Soleil sans lunettes d'éclipse (ISO 12312-2),
même caché à 90 %.

### Moon tracker

Lever, coucher, heure où la Lune est la plus haute et sa hauteur, sur une courbe de sa
hauteur au fil de la journée, vus de la **Home zone**, à environ une minute près. Une
deuxième vue donne sa distance et sa taille apparente, sur une barre du périgée à l'apogée,
puis le prochain périgée, le prochain apogée et la prochaine pleine lune, et signale une
super lune.

### Orbit lab

Trois calculateurs de mécanique spatiale autour de la Terre, de la Lune ou de Mars, dont les
valeurs restent sur la carte SD :

| Calculateur | Donne |
| --- | --- |
| **Orbit** | Période, vitesse et vitesse de libération à une altitude, tours par jour, décalage de la trace au sol vers l'ouest ; signale une orbite stationnaire (35 786 km pour la Terre) |
| **Hohmann transfer** | Les deux poussées entre deux orbites circulaires, leur total et la durée du trajet, avec un dessin (de 400 km à l'orbite géostationnaire : 2,40 + 1,46 = 3,85 km/s, 5 h 17 min) |
| **Rocket equation** | Le delta-v de Tsiolkovski à partir de l'Isp du moteur et des masses pleine et à vide, le rapport de masse, la vitesse d'éjection, et ce que ce delta-v permet |

### Docking game

Menu **Docking game** de Space Shuttle. Amarre ta capsule au port d'une station
spatiale, sur six axes. La physique est newtonienne : chaque appui tire une impulsion qui
ajoute un peu de vitesse, et rien ne freine tout seul. Il faut arriver à 0 m centré, droit
et lentement.

**OK** change le groupe de commandes des flèches (affiché en haut à droite) :

| Groupe | Gauche / Droite | Haut / Bas |
| --- | --- | --- |
| **MOVE** | glisser à gauche / à droite | monter / descendre |
| **TURN** | lacet (tourner le nez) | tangage (lever / baisser le nez) |
| **FWD** | roulis | avancer / freiner |

Maintenir une flèche tire des impulsions en rafale. **Retour** : menu.

À l'écran : le réticule fixe est ta caméra, la croix est fixée sur le port. Le bandeau donne
la distance et la vitesse (négative = tu te rapproches). Les six voyants sous le bandeau
passent au plein quand un axe est dans la tolérance : approche, Y, Z, roulis, tangage, lacet.
La ligne du bas détaille le groupe en cours, avec les vitesses. Un rond clignotant au bord
indique où est le port s'il sort du champ.

| Niveau | Départ | Tolérances au contact |
| --- | --- | --- |
| **Easy** | 50 m, décalé, déjà droit | 0,35 m, 0,30 m/s |
| **Normal** | 80 m, décalé et tourné sur les trois axes | 0,25 m, 2°, 0,25 m/s |
| **Hard** | 120 m, en dérive et en rotation, 500 impulsions de carburant | 0,20 m, 1°, 0,20 m/s |

Le score récompense la vitesse, l'économie d'impulsions et la précision ; le meilleur score
est gardé jusqu'à la fermeture de l'app.

## Marlin

`marlin.fap`. Tout est calculé sur le Flipper, sans internet. Chaque écran s'explique sur le
Flipper (champs, touches, lecture du résultat, limites) : maintenir **OK** sur son entrée du
menu, ou ouvrir **Guide** (textes en anglais, comme l'interface).

**À lire avant de s'en servir.** Ce sont des prédictions astronomiques : le vent et la pression
peuvent décaler le niveau réel de plusieurs décimètres, et une surcote de tempête de beaucoup
plus. Le calcul de profondeur part de la sonde que tu lis sur ta carte : il ne connaît ni
l'envasement, ni la houle, ni l'enfoncement du bateau en route. Le cap est une ligne droite
qui ignore les bancs de sable, les chenaux, le trafic et les courants. Marlin est une aide,
pas un instrument de navigation : il ne remplace ni les tables officielles ni les cartes
marines.

### Ports

Marlin prédit les marées de 82 ports : les 9 ports de la côte belge et de l'Escaut, avec un
modèle calé sur les tables officielles belges, et 73 grands ports d'Europe de l'Ouest, de
Dunkerque à Trieste et de Newlyn à Cuxhaven. **Tide port** les range par région, dans cet
ordre (noms écrits comme sur le Flipper, sans accents) :

| Région | Ports | Niveau de référence |
| --- | --- | --- |
| Belgium | Nieuwpoort, Oostende, Blankenberge, Zeebrugge | LAT (ou TAW) |
| Scheldt | Vlissingen, Prosperpolder, Antwerpen, Terneuzen, Hansweert | LAT (ou TAW) |
| Hauts-de-France | Dunkerque, Calais, Boulogne | CD |
| Normandy | Dieppe, Le Havre, Ouistreham, Cherbourg | CD |
| Brittany | Saint-Malo, Roscoff, Brest, Concarneau, Port-Tudy, Le Crouesty | CD |
| Bay of Biscay | Saint-Nazaire, Les Sables, La Rochelle, Arcachon, Boucau-Bayonne, Socoa | CD |
| North Spain | Bilbao, Santander, Gijon, A Coruna, Vigo | LAT |
| Portugal | Leixoes, Cascais, Lagos | LAT |
| Gulf of Cadiz | Huelva, Cadiz, Tarifa, Algeciras, Ceuta | LAT |
| Spain (Med) | Malaga, Almeria, Cartagena, Alicante, Valencia, Barcelona, Palma | LAT |
| France (Med) | Port-Vendres, Sete, Marseille, Toulon, Nice, Ajaccio | CD |
| Italy | Genova, Livorno, Civitavecchia, Napoli, Palermo, Cagliari, Venezia, Trieste | LAT |
| UK South | Dover, Newhaven, Portsmouth, Weymouth, Plymouth, Newlyn, St Helier | CD (St Helier : LAT) |
| UK East | Sheerness, Harwich, Lowestoft, Immingham, North Shields | CD (North Shields : LAT) |
| UK West | Avonmouth, Milford Haven, Holyhead, Liverpool | CD |
| North Sea | Hoek v Holland, IJmuiden, Den Helder, Cuxhaven | LAT |
| My tables | Tes propres tables, voir [Tes propres tables de marée](#tes-propres-tables-de-marée) | Nommé dans le fichier |

Les heures de marée sont l'heure locale du port, heure d'été comprise, comme dans ses tables
officielles : heure du Royaume-Uni pour le Royaume-Uni et le Portugal, heure d'Europe centrale
partout ailleurs. Les écrans de la Lune et du Soleil gardent la Home zone. Les niveaux de
référence sont expliqués sous [Écrans](#écrans).

| Ports | Ce qui est calculé | Précision |
| --- | --- | --- |
| Nieuwpoort, Oostende, Zeebrugge | Heures et hauteurs, courbe complète (49 composantes harmoniques) | ≈ 4 min et 4-5 cm d'écart type avec les tables officielles ; au pire 18 min et 13 cm (janvier et juin 2025) |
| Blankenberge | Idem, interpolé entre Oostende et Zeebrugge | non comparé |
| Vlissingen, Prosperpolder, Antwerpen | Heures et hauteurs déduites de Zeebrugge (ports rattachés), courbe en demi-sinusoïdes | ≈ 5-7 min et 5 cm d'écart type ; au pire 28 min et 13 cm (janvier 2025, le mois qui a servi au réglage) |
| Terneuzen, Hansweert | **Heure de la pleine mer seulement**, par l'écart moyen officiel avec Antwerpen | approximatif : l'écart réel varie de quelques dizaines de minutes |
| Manche, Atlantique et mer du Nord : des Hauts-de-France au golfe de Cadix, les trois régions du Royaume-Uni, North Sea | Heures et hauteurs, courbe complète (prédiction harmonique, voir [Méthode](#méthode)) | Contre les prédictions officielles du UK Hydrographic Office pour 17 ports britanniques : erreur médiane de 2 à 10 min sur l'heure, biais de hauteur sous 11 cm environ. Contre les pleines et basses mers mesurées en France et en Espagne (septembre à novembre 2026, surcotes météo comprises) : écart médian de 4 à 13 min et de 5 à 15 cm. Là où la pleine mer dure (Le Havre, Ouistreham, Portsmouth, Weymouth), son heure est moins nette : jusqu'à 30 à 60 min |
| Méditerranée : Spain (Med), France (Med), Italy | Idem | La marée ne fait que 10 à 40 cm, et le vent et la pression font souvent bouger la mer davantage : heures bonnes à une demi-heure près seulement |
| My tables | Les marées du fichier, courbe en demi-sinusoïdes entre elles | celle de ta table |

Pour les ports rattachés, le réglage ne repose que sur janvier 2025 ; un contrôle sur trois
jours de juin à Antwerpen donne jusqu'à 17 minutes et 15 cm d'écart. Pour Terneuzen et
Hansweert, il n'y a ni hauteur, ni courbe, ni calcul de profondeur : je n'ai pas trouvé de
constantes de marée librement utilisables pour la Zélande intérieure.

**Doubles pleines mers.** En Manche, la pleine mer dure souvent, ou arrive deux fois (la tenue
du plein du Havre, de Portsmouth…). Marlin la montre comme une seule pleine mer, au plus haut
des deux sommets : deux pleines mers à moins de 4 heures d'écart, séparées par un creux de
moins de 20 % du marnage, sont fusionnées. Les doubles basses mers suivent la même règle. La
courbe montre toujours les deux sommets.

Southampton n'est pas dans la liste : son seul enregistrement utilisable est ancien
(1935-1990), et sa double pleine mer sortait à environ une heure des heures officielles.

### Écrans

- **Tide table** : pleines et basses mers du jour, à l'heure locale du port, et le niveau
  actuel avec le sens de la marée. **Gauche / Droite** : port (tous les ports, dans l'ordre
  des régions). **Haut / Bas** : jour. **OK** : aujourd'hui.
- **Tide port** : le choix du port, région par région. La liste des régions donne le nombre
  de ports de chacune. **Haut / Bas** : se déplacer. **Droite** ou **OK** : ouvrir une
  région. **Gauche** : retour aux régions. **OK** sur un port : le choisir et ouvrir sa Tide
  table. Un point marque le port utilisé et sa région.
- **Tide curve** : la courbe sur 24 h. **Gauche / Droite** déplace le curseur par 10 minutes
  pour lire la hauteur à une heure donnée (il passe au jour voisin en bout de courbe).
  **Haut / Bas** : port. **OK** : revenir à maintenant.
- **Depth & draft** : calcul de profondeur. Tu saisis le **tirant d'eau** (Draft), la **sonde
  de la carte** à l'endroit visé (Chart, en mètres sous le zéro des cartes ; négative pour
  une zone qui découvre) et le **pied de pilote** voulu (Margin). L'écran donne la hauteur
  d'eau et l'eau sous la quille maintenant, la hauteur de marée nécessaire
  (tirant d'eau + pied de pilote − sonde), le verdict (`OK UNTIL 22:36`, `TOO SHALLOW NOW`,
  `AGROUND NOW`…) et les créneaux du jour où il y a assez d'eau.
  **Haut / Bas** (ou OK) : champ. **Gauche / Droite** : valeur, par 10 cm (maintenir pour
  défiler), ou port. Les valeurs sont mémorisées sur la carte SD (`marine.bin`).
- **Springs & neaps** : le marnage de chacun des 16 prochains jours, avec la date de la
  prochaine vive-eau (S) et de la prochaine morte-eau (N).
- **Course & distance** : cap vrai et magnétique, distance en milles, durée à la vitesse
  choisie et cap retour entre Nieuwpoort, Oostende, Blankenberge, Zeebrugge, Vlissingen,
  Breskens, Dunkerque, Gravelines, Calais, Boulogne et Ramsgate (entrées des ports, saisies
  à la minute d'arc près : à vérifier sur la carte). Pas de route vers Anvers ou Terneuzen :
  une ligne droite n'a pas de sens sur l'Escaut.
  **Haut / Bas** : départ. **Gauche / Droite** : arrivée. **OK** : vitesse (4 à 25 nœuds).
  **OK long** : déclinaison magnétique, 2° E par défaut, à régler d'après ta carte.
- **Moon phase** et **Sun & golden hour** : les mêmes écrans que dans Chronoflip.
- **Navigation** : les outils de la section [Navigation](#navigation) ci-dessous.

Dans les écrans de marée, **OK long** change le niveau de référence des hauteurs :

- Belgique et Escaut : **LAT** (zéro des cartes marines, par défaut ; renommé ALAT en 2026)
  ou **TAW** (comme les tables grand public).
- Les autres ports : leur zéro des cartes (par défaut) ou **MSL** (niveau moyen de la mer).
  **CD** est le zéro des cartes des tables officielles (zéro hydrographique en France, chart
  datum de l'Amirauté au Royaume-Uni), pour les ports français et britanniques qui ont des
  observations récentes. **LAT** est la plus basse mer astronomique calculée par Marlin sur
  2020-2038 ; elle tient lieu de zéro des cartes en Espagne, au Portugal, en Italie, aux
  Pays-Bas, en Allemagne, à St Helier et à North Shields. Elle est proche du zéro des cartes,
  mais vérifie le zéro de ta carte.
- Tes tables : les hauteurs du fichier, au-dessus du niveau qu'il nomme.

Le calcul de profondeur travaille toujours par rapport au zéro des cartes (pour tes tables,
le niveau du fichier).

### Tes propres tables de marée

Marlin peut aussi montrer des tables de marée que tu copies sur la carte SD : les tables
officielles d'un port qu'il ne connaît pas, ou d'un port dont tu veux suivre exactement les
chiffres officiels. Chaque fichier CSV de `apps_data/flipverse/tides/` devient un port de la
région **My tables** (12 fichiers au plus, lus au lancement de Marlin, rangés par nom). Le
pack SD y met un `README.txt` qui explique le format. Une table ressemble à ceci :

```text
# name: Saint-Malo
# zone: BRU
# times: local
# datum: ZH
2027-01-05,03:12,HW,10.85
2027-01-05,09:40,LW,2.10
```

- Les lignes d'en-tête sont facultatives. `name` : le nom affiché (15 caractères au plus ;
  par défaut, le nom du fichier). `zone` : le fuseau horaire du port : `BRU` (heure d'Europe
  centrale), `LON` (heure du Royaume-Uni), `UTC`, un autre code de ville de Flipverse, ou un
  nom comme `Europe/Paris` (par défaut, la Home zone). `times` : `local` (par défaut) ou
  `UTC`. `datum` : le nom du niveau de référence affiché avec les hauteurs, 5 caractères au
  plus (par défaut `CD`).
- Ensuite une marée par ligne : date, heure, `HW` ou `LW`, hauteur en mètres (facultative).
  Acceptés aussi : des points-virgules (alors avec la virgule décimale, `10,85`), des
  tabulations ou des espaces entre les champs ; des dates écrites `05/01/2027` ;
  `High`/`Low`, `PM`/`BM`, `Pleamar`/`Bajamar`, `HW`/`NW`. Sans type, les marées les plus
  hautes sont les pleines mers. Une table avec les heures seulement marche aussi, sans
  hauteurs.
- La Tide table affiche « From your table » ; un jour absent du fichier affiche « No tide
  this day in your table ». La courbe est tracée en demi-sinusoïdes entre les marées du
  fichier.
- Marlin garde le port choisi par son numéro dans `marine.bin` : ajouter ou retirer des
  fichiers de tables peut le faire passer à un autre port.

Dans l'[émulateur](#émulateur), la carte SD contient déjà `Example.csv`, une prédiction de
Saint-Malo par Marlin (décembre 2026 à janvier 2028) nommée « Example », pour montrer
**My tables**.

**Sur un ordinateur**, `tools/tides.py` fabrique ces fichiers. Il n'a besoin que de la
bibliothèque standard de Python ; les noms de fuseaux comme `Europe/Paris` demandent
Python 3.9 ou plus récent, et sous Windows `pip install tzdata`.

```sh
python3 tools/tides.py convert table.xlsx -o Saint-Malo.csv --tz Europe/Paris
python3 tools/tides.py export Brest --from 2027-01-01 --days 365 -o brest-2027.xlsx
python3 tools/tides.py ports
```

- `convert` transforme des tables officielles enregistrées en CSV ou en Excel `.xlsx` en CSV
  pour le Flipper : une marée par ligne ou un jour par ligne, titres de colonnes comme PM/BM
  ou High/Low, virgules décimales, dates avec le jour en premier, noms de mois en plusieurs
  langues. Options : `--name`, `--zone` (le fuseau du port sur le Flipper, `BRU` par
  défaut), `--tz` (le fuseau des heures de la table : `local`, `UTC`, `+01:00` ou un nom
  comme `Europe/Paris`), `--datum`, `--feet`, `--sheet`.
- `export` écrit les prédictions de Marlin pour un de ses ports européens, en CSV (le format
  du Flipper) ou en XLSX. Options : `--from AAAA-MM-JJ`, `--days`, `--datum CD` ou `MSL`,
  `--utc`, `-o fichier`.
- `ports` liste les ports européens.

Copie le CSV dans `apps_data/flipverse/tides/` sur la carte SD et relance Marlin.

### Méthode

Nieuwpoort, Oostende, Zeebrugge : prédiction harmonique à 49 composantes, avec les constantes
publiées pour ces marégraphes (« Harmonic tidal predictions », Infrastructuur in het
Leefmilieu 1/99, analyses 1978-1996), puis calées sur les tables officielles de janvier et
juin 2025 : niveau moyen ajusté, onde annuelle réduite de moitié, deux petites ondes
retournées, une onde très incertaine écartée. Vlissingen, Prosperpolder, Antwerpen : pour la
pleine mer et la basse mer, décalage en temps et hauteur calculés à partir de la marée de
Zeebrugge (relations linéaires ajustées sur les Getijtafels 2025). Terneuzen et Hansweert :
écarts moyens de pleine mer publiés dans les Getijtafels de la Vlaamse Hydrografie.

Les ports européens utilisent une prédiction harmonique générique (nombres de Doodson et
corrections nodales), la même dans le code C et dans `tools/tide_model.py` :

- **Constantes** : TICON-3 (Hart-Davis, Dettmering, Seitz 2022, DGFI-TUM, CC BY 4.0,
  doi:10.1594/PANGAEA.951610), 39 composantes analysées sur les enregistrements des
  marégraphes de GESLA-3 (M1 est laissée de côté). Chaque port prend le marégraphe de TICON-3
  situé à moins de 2,5 km qui colle le mieux aux observations récentes (sans observations, le
  plus long enregistrement côtier). Deux conventions de TICON-3 ont été vérifiées contre les
  constantes publiées par la NOAA aux mêmes marégraphes américains (SA comptée depuis le
  périgée solaire, S1 = T) ; les arguments astronomiques concordent avec pyTMD à 0,1° près.
- **Ondes d'eau peu profonde** : dix composantes absentes de TICON-3 (MO3, 2SM2, MSN2, 3MS4,
  2MN6, 2MS6, MSN6, 2SM6, 3MS8, 2MS8), qui dessinent les doubles pleines mers de la Manche,
  sont ajustées sur trois mois d'observations (du 1er septembre au 30 novembre 2026) de l'IOC
  Sea Level Station Monitoring Facility (VLIZ / UNESCO-IOC, doi:10.14284/482), une fois la
  surcote météo retirée. Elles ne sont gardées que là où elles améliorent la prédiction de
  novembre quand on les ajuste sur septembre et octobre : 22 ports, surtout en Manche et au
  Royaume-Uni.
- **Zéro des cartes** : les observations de l'IOC aux marégraphes français et britanniques
  sont des hauteurs au-dessus du zéro des cartes des tables officielles. Le niveau moyen
  au-dessus de ce zéro est la médiane de l'écart observation moins prédiction sur septembre
  à novembre 2026, moins 0,09 m : l'excès d'automne mesuré sur 13 ports britanniques par
  rapport aux valeurs de l'Amirauté. Après cette correction, le zéro concorde avec le zéro
  officiel à 5 cm près environ. Ailleurs, le zéro est la plus basse mer astronomique (LAT) :
  le niveau le plus bas prédit sur 2020-2038, un cycle nodal complet.

Les prédictions EasyTide du UK Hydrographic Office n'ont servi qu'à vérifier les résultats,
pas comme données. Les constantes de `src/tide_ports.inc` et de `data/tide_ports.json` sont
adaptées de TICON-3 sous licence CC BY 4.0 (arrondies, avec les ondes d'eau peu profonde, le
niveau moyen et le zéro ajoutés) ; `tools/gen_tides.py` les fabrique (voir [Organisation du
code](#organisation-du-code)).

### Navigation

La page **Navigation** de Marlin. **Haut / Bas** : champ, **Gauche / Droite** : valeur
(maintenir pour aller plus vite). Les valeurs sont gardées dans `tools.bin`.

- **Course to steer** : le cap à suivre pour tenir une route fond malgré le courant. Tu
  saisis la route voulue, la vitesse surface du bateau, la direction du courant (là où il
  porte) et sa vitesse, et la distance. L'écran donne le cap vrai et magnétique à suivre
  (avec la déclinaison réglée dans Course & distance), la vitesse fond, la durée et l'heure
  d'arrivée. La dérive due au vent n'est pas comptée.
- **Speed / time / distance** : choisis la grandeur à trouver et saisis les deux autres.
  Pour une durée, l'heure d'arrivée si tu pars maintenant.
- **Lights & horizon** : la distance de ton horizon, la distance à laquelle un feu d'une
  hauteur donnée se lève sur l'horizon (2,08 × √h, réfraction standard) et celle à laquelle
  tu le verras, limitée par sa portée nominale.
- **Anchoring** : la longueur de chaîne à filer (3, 5 ou 7 fois la profondeur à pleine mer
  plus la hauteur de l'étrave) et le rayon d'évitage.
- **Beaufort** : la force et son nom d'après le vent en nœuds, en m/s et km/h, et la hauteur
  probable des vagues au large (OMM).

## Sextant

`sextant.fap` : le ciel et la navigation astronomique, depuis la **Home zone**. Tout est
calculé sur le Flipper, sans internet ; les calculs du ciel sont vérifiés contre PyEphem
(voir [Émulateur](#émulateur)).

### Star finder

Les 57 étoiles de navigation de l'almanach nautique et Polaris, avec leur hauteur et leur
direction maintenant. La **liste** montre les étoiles levées, les plus brillantes d'abord,
avec magnitude, hauteur et direction ; le bandeau dit « daylight » tant que le Soleil est
plus haut que −6°. **OK** passe à la **carte du ciel** : horizon en cercle, nord en haut, est
à droite, zénith au centre, étoiles brillantes plus grosses, avec la constellation, la
magnitude, la hauteur à la minute d'arc et l'azimut de l'étoile choisie. **Haut / Bas** :
étoile précédente / suivante.

Les positions sont précessées à la date et justes à environ 2 minutes d'arc (sans nutation
ni aberration) : assez pour trouver une étoile, pas pour calculer une droite de hauteur.

### Noon sight

La latitude par la hauteur du Soleil à midi, le point classique au sextant. Tu saisis la
hauteur du bord inférieur lue au sextant (**Hs**, degrés puis minutes : un appui change de
0,1′, un maintien de 1′ par pas), la correction d'index (**IC**, à ajouter : + quand l'erreur
d'index est hors de l'arc), ta hauteur d'œil et si le Soleil est au sud ou au nord. L'app
applique la dépression, la réfraction, la parallaxe et le demi-diamètre, prend la
déclinaison du Soleil au midi vrai et donne la hauteur vraie **Ho** et la **latitude**. Le
bandeau donne l'heure du midi vrai à la longitude de la Home zone ; la dernière ligne donne
la hauteur attendue à la Home zone, pour vérifier une lecture.

Prends la plus grande hauteur atteinte : le Soleil cesse de monter à midi. Le Soleil est
calculé à environ 0,01° (Meeus) : une bonne visée donne la latitude à environ un mille. Un
outil de secours et d'apprentissage, qui ne remplace pas les éphémérides nautiques.

### Astro clock

UTC, jour julien et MJD, jour de l'année, temps sidéral moyen de Greenwich et temps sidéral
local à la Home zone, équation du temps et heure solaire vraie (celle d'un cadran solaire),
semaine et secondes GPS (GPS = UTC + 18 s), temps Unix.

### Meteor showers

Les 13 principaux essaims d'étoiles filantes, à partir de celui en cours ou du prochain :
date du pic et période d'activité (valeurs moyennes du calendrier de l'International
Meteor Organization ; le pic peut bouger d'un jour), ZHR, vitesse, hauteur et direction du
radiant maintenant, éclairement de la Lune la nuit du pic, et la comète ou l'astéroïde
d'origine. **Gauche / Droite** : essaim. **OK** : revenir au prochain.

**Moon phase** : le même écran que dans Chronoflip.

## Afterglow

`afterglow.fap` : les écrans de veille. Tous tournent tout seuls ; **OK** relance
l'animation.

### Retro

- **Starfield** : voyage dans les étoiles, **Haut / Bas** règle la vitesse.
- **Code rain** : pluie de caractères façon film de hackers.
- **Pipes** : des tuyaux qui se construisent jusqu'à remplir l'écran.
- **3D maze** : promenade dans un labyrinthe en fil de fer.
- **Flying floppies** : des disquettes qui traversent l'écran.

### Demoscene

- **Bouncing logo** : le logo FLIPVERSE rebondit et change de style à chaque bord. Quand il
  touche pile un coin, l'écran fête ça (« CORNER! », bip, LED verte) et compte les coins.
- **Game of life** : l'automate de Conway sur un tore de 64 × 32 cellules. Il repart tout seul
  quand la population s'éteint ou se fige.
- **Fire**, **Tunnel**, **Plasma** : effets calculés pixel par pixel, tramés en 1 bit pour
  simuler des niveaux de gris.
- **Lissajous** : figures d'oscilloscope sur graticule, qui tournent et changent toutes les
  15 secondes.

### Space

- **Rocket launch** : compte à rebours, allumage, décollage, max-Q, largage des boosters et
  du premier étage, mise en orbite, avec la télémétrie (temps de vol accéléré).
- **Hyperspace** : croisière, chargement de l'hyperpropulseur, saut, tunnel, puis sortie près
  d'une planète.
- **Starship** : un vaisseau 3D à facettes ombrées, à faire tourner avec les flèches.
- **Docking** : approche d'une station jusqu'à l'amarrage, vue de la caméra d'alignement, avec
  distance, vitesse et écarts.

Les vaisseaux, la fusée et la station sont des dessins originaux.

## Chronoflip

`chronoflip.fap` : les horloges de geek et les outils du temps.

### Horloge binaire et fuseaux horaires

L'horloge du Flipper donne l'heure locale, sans notion de fuseau. Règle donc **Home zone**
dans le menu de l'app sur la ville dont ton Flipper affiche l'heure (Brussels par défaut) :
l'heure des autres villes s'en déduit, heure d'été et heure d'hiver comprises.

- **Vue une ville** : heures, minutes et secondes en binaire, avec le nom de la ville, son
  décalage UTC du moment et `+1d` / `-1d` quand elle est déjà au lendemain ou encore à la veille.
- **Vue monde** : quatre villes à la fois, heures (5 bits) et minutes (6 bits). Un `+` ou un `-`
  après le code de la ville signale le lendemain ou la veille.

Villes : Los Angeles, New York, São Paulo, UTC, London, Brussels, Dubai, Delhi, Bangkok,
Hong Kong, Tokyo, Sydney. Pour en ajouter une, ajoute une ligne au tableau `zones` de
`src/zones.c` (avec ses coordonnées, utilisées par l'écran du soleil) et augmente `ZONE_COUNT`
dans `src/app.h`.

Les règles de changement d'heure (Europe, États-Unis, Australie) sont codées en dur : si un
pays les modifie un jour, il faudra mettre `src/zones.c` à jour.

### Horloges et outils

- **Flip clock** : horloge à palettes, les volets basculent à chaque changement de minute.
- **Analog clock** : cadran à aiguilles, avec l'heure, la date et la ville.
- **Stopwatch** : chronomètre au centième, avec les deux derniers tours.
- **Pomodoro** : 4 sessions de concentration (25 min par défaut), pauses de 5 min, puis une
  pause longue de 15 min. Chaque fin de phase bipe, vibre et allume la LED, même si un autre
  écran de l'app est affiché.
- **Calendar** : le mois avec les numéros de semaine ISO et le jour en surbrillance.
- **Moon phase** : aspect de la lune, phase, pourcentage éclairé, âge et prochaine pleine ou
  nouvelle lune. L'image est inversée si la ville d'origine est dans l'hémisphère sud.
- **Sun & golden hour** : lever et coucher du soleil, golden hour (soleil entre −4° et +6°)
  et heure bleue (entre −6° et −4°), le matin et le soir, pour les 12 villes. La ligne du bas
  dit en direct si on est en golden hour ou en heure bleue, et combien de temps il reste, ou
  dans combien de temps commence la prochaine golden hour.

Le chronomètre et le Pomodoro continuent de tourner quand on revient au menu ou qu'on passe
sur un autre écran ; ils s'arrêtent quand on quitte l'app.

Précision : les heures du soleil sont à 3 minutes près, la phase de lune à quelques dixièmes
de pour cent d'éclairage près, et les dates des phases à environ une demi-heure près.

## Ohm Sweet Ohm

`ohm_sweet_ohm.fap` : l'électronique de l'établi. Sauf mention contraire, dans ces outils : **Haut / Bas** choisit le champ, **Gauche / Droite** change la valeur (maintenir pour défiler). Les choix sont mémorisés sur la carte SD, dans `tools.bin`.

- **Resistor colors** : le code couleur des résistances à 4 ou 5 bagues. **Gauche /
  Droite** : bague. **Haut / Bas** : couleur (seules les couleurs permises pour cette bague
  défilent). **OK** : 4 ou 5 bagues, en gardant la valeur. Affiche la valeur, la tolérance
  et la série normalisée qui la contient (E12, E24 ou E96). L'écran du Flipper n'a pas de
  couleurs : les bagues sont nommées en dessous du dessin (BLK, BRN, RED, ORG, YEL, GRN, BLU,
  VIO, GRY, WHT, GLD, SLV).
- **LED resistor** : la résistance série pour 1 à 6 LED (rouge, jaune, orange, verte,
  verte 3 V, bleue, blanche, UV, infrarouge, avec leur tension directe typique), selon
  l'alimentation (3 à 24 V) et le courant (1 à 50 mA). Donne la valeur exacte, la valeur E24
  juste au-dessus, le courant obtenu, la puissance dissipée et la puissance de résistance à
  choisir (au moins le double).
- **Voltage divider** : pour une tension d'entrée et une tension de sortie voulue (par pas
  de 0,1 V), la meilleure paire de résistances E24, la tension obtenue avec son écart, et le
  courant du pont. Pratique pour ramener une tension vers une entrée analogique.
- **555 timer** : le NE555 en astable. Pour R1, R2 (100 Ω à 1 MΩ) et C (1 nF à 68 µF) :
  fréquence, temps haut et bas, rapport cyclique, et le signal dessiné. **OK** fait entendre
  la fréquence sur le haut-parleur (de 20 Hz à 8 kHz), ou clignoter la LED au rythme de la
  sortie quand elle est plus lente.
- **Number bases** : un nombre de 8 ou 16 bits en décimal, signé, hexadécimal, octal et
  binaire, avec son caractère ASCII ou le nom du caractère de contrôle. **Haut / Bas** : ±1.
  **Gauche / Droite** : bit sous le curseur. **OK** : inverser ce bit. **OK long** : 8 ou
  16 bits.

Les calculs suivent les formules usuelles : hyperfocale H = f² / (N × c) + f ; NE555 :
temps haut 0,693 × (R1 + R2) × C, temps bas 0,693 × R2 × C. Les résultats sont indicatifs :
vérifie la fiche technique des composants.

## Squawk

`squawk.fap` : l'aviation. Le calculateur de vol des pilotes, cousin électronique de l'E6B,
avec un aide-mémoire pour la radio et la tour. Tout est calculé sur le Flipper. Chaque écran
s'explique sur le Flipper : maintenir **OK** sur son entrée du menu, ou ouvrir **Guide**
(textes en anglais, comme l'interface). Les unités sont celles des cartes : pieds, nœuds,
milles nautiques, hectopascals, degrés Celsius. Les valeurs restent sur la carte SD
(`squawk.bin`).

**Une aide à la formation et à la préparation**, pas un instrument certifié : vérifie les
résultats avec le manuel de vol et les documents officiels avant de voler.

### Calculateur de vol

**Haut / Bas** : champ. **Gauche / Droite** : valeur (maintenir pour aller plus vite).

- **Wind triangle** : le triangle des vitesses. À partir de la route tracée sur la carte, de
  la vitesse vraie, du vent (d'où il vient, et sa force), de la longueur de la branche et de
  la déclinaison magnétique : le cap à tenir, vrai et magnétique, la dérive, la vitesse sol
  et la durée de la branche. **OK** dessine le triangle : le vecteur air plus le vent donne
  le vecteur sol.
- **Crosswind** : le vent de face (ou arrière) et le vent de travers sur une piste, à partir
  de son numéro et du vent donné par la tour ou l'ATIS, aussi dans les rafales ou pour
  l'autre sens de piste. À comparer avec le vent de travers maximal démontré de ton avion.
- **Airspeed & density alt** : à partir de l'altitude, du QNH, de la température extérieure
  et de la vitesse indiquée : l'altitude-pression, l'écart avec l'atmosphère standard,
  l'altitude-densité (celle que ressentent les ailes et le moteur : une journée chaude sur un
  terrain en altitude ajoute des milliers de pieds), la vitesse vraie (formule
  compressible) et le nombre de Mach. Les erreurs d'instrument et de position sont ignorées.
- **Fuel** : l'autonomie, le temps de vol et la distance avant d'entamer la réserve finale
  (45 min est courant en VFR), la quantité de réserve et la consommation aux 100 NM, en
  litres ou en gallons US.
- **Standard atmosphere** : l'atmosphère standard OACI du niveau de la mer au FL650, par pas
  de 500 ft : température, pression en hPa et en pouces de mercure, masse volumique et son
  rapport à celle du niveau de la mer, vitesse du son.

Vérifié par `emulator/tests/squawk_test.py` : l'atmosphère contre la table de l'OACI
(Doc 7488), les autres formules contre une version indépendante écrite d'après les manuels.

### Aide-mémoire

- **ICAO alphabet** : l'alphabet et les chiffres de la radiotéléphonie (TREE, FIFE, NINER),
  avec les syllabes accentuées et le code morse. **OK** joue le morse sur le buzzer et la LED
  verte, à 12 mots par minute.
- **Transponder codes** : un transpondeur à régler (en octal : 4096 codes) avec son bouton
  **IDENT**, et le sens des codes spéciaux : 7500 détournement, 7600 panne radio,
  7700 urgence, 7000 VFR en Europe, 1200 en Amérique du Nord.
- **Light signals** : les signaux lumineux de la tour, utilisés en cas de panne radio,
  montrés par la LED, fixes ou clignotants, avec la façon d'y répondre.

## Mendeleev

`mendeleev.fap` : la chimie. Le tableau périodique, un calculateur de masse molaire, les
constantes physiques et un convertisseur d'unités. Chaque écran s'explique sur le Flipper :
maintenir **OK** sur son entrée du menu, ou ouvrir **Guide**. Les choix restent sur la carte
SD (`mendeleev.bin`).

- **Periodic table** : les 118 éléments sur un seul écran, une case chacun, les lanthanides
  et les actinides sur les deux lignes du bas. Chaque famille a son motif (plein : métal
  alcalin, rayures : alcalino-terreux, points : métalloïde, cadre : non-métal, cadre avec un
  point : gaz noble… ; le guide les donne tous). **OK** ouvre la fiche de l'élément : numéro
  atomique, symbole, masse molaire (ou nombre de masse de l'isotope le plus stable), famille,
  groupe et période, état à 20 °C, électronégativité de Pauling, températures de fusion et
  d'ébullition, masse volumique, année de découverte et configuration électronique.
- **Molar mass** : une formule de 6 parties au plus (pour Ca(OH)2, saisir Ca, O2, H2), ou
  l'une des 17 formules toutes faites (eau, glucose, caféine, aspirine…) : sa masse molaire,
  sa composition en masse, et le nombre de moles dans une masse donnée.
- **Constants** : 25 constantes physiques, valeurs CODATA 2022. Depuis 2019 le SI fixe
  exactement c, h, e, k et NA : les constantes qui en découlent sont exactes elles aussi.
- **Unit converter** : une valeur dans toutes les autres unités de sa grandeur (longueur,
  masse, température, pression, énergie, vitesse, volume, puissance), avec une puissance de
  dix pour les très grands et les très petits nombres.

Masses atomiques de l'IUPAC, autres données du paquet Python `mendeleev`, écrites dans
`src/elements.inc` par `tools/gen_elements.py`. Vérifié par `emulator/tests/mendeleev_test.py` :
la disposition du tableau, des éléments bien connus, et les masses molaires de composés
courants.

## Liftoff

`liftoff.fap` : la fusée modèle réduit. Une trousse de terrain : les données des moteurs, un
simulateur de vol, la taille du parachute, les distances de sécurité et un compte à rebours.
Chaque écran s'explique sur le Flipper : maintenir **OK** sur son entrée du menu, ou ouvrir
**Guide**. Les valeurs restent sur la carte SD (`liftoff.bin`).

**Liftoff n'allume jamais rien.** Sers-toi d'un boîtier de lancement avec clé de sécurité, et
respecte le code de sécurité de ton association nationale et les règles locales.

- **Motors** : 13 moteurs certifiés courants (Estes A3, A8, B4, B6, C6, C11, D12, E9, E12,
  F15 ; AeroTech F39, G40, G80) avec leur courbe de poussée : impulsion totale et classe,
  poussée moyenne et maximale, durée de combustion, diamètre, masse chargée et retards
  d'éjection vendus. Un code comme C6-5 se lit : classe C (5 à 10 N·s), 6 N de poussée
  moyenne, éjection 5 s après la fin de la combustion.
- **Apogee & delay** : simule le vol jusqu'au point le plus haut, pour un moteur, la masse de
  la fusée sans moteur, son diamètre, son coefficient de traînée et la longueur de la tige de
  lancement. Donne l'apogée en mètres et en pieds, le retard d'éjection à choisir (le plus
  proche du temps entre la fin de la combustion et l'apogée), la vitesse maximale, la vitesse
  en sortie de tige (sous 14 m/s environ, la fusée peut se mettre dans le vent ou culbuter)
  et le rapport poussée / poids. **OK** montre la courbe d'altitude. Le vol est vertical,
  sans vent, dans l'atmosphère standard : un vrai vol monte un peu moins haut.
- **Parachute** : le diamètre d'un parachute rond pour une vitesse de descente (3,5 à 5 m/s
  pour une fusée modèle réduit), la durée depuis l'apogée et la dérive par un vent de 4 m/s.
- **Range safety** : la taille minimale du terrain et la distance des spectateurs pour une
  classe de moteur, d'après le Model Rocket Safety Code de la NAR. Les règles nationales et
  locales passent avant.
- **Countdown** : des bips et la LED rouge, puis LIFTOFF en vert. Il n'allume pas le moteur :
  appuie sur le bouton de ton boîtier de lancement à zéro.

Les données des moteurs viennent des certifications publiées par thrustcurve.org, écrites
dans `src/motors.inc` par `tools/gen_motors.py`. Vérifié par `emulator/tests/liftoff_test.py` :
chaque courbe de poussée donne l'impulsion totale certifiée, et les apogées correspondent à
une intégration de Runge-Kutta indépendante.

## Touchdown

`touchdown.fap` : un jeu d'atterrissage. Aux commandes d'un avion léger en approche finale,
avec la piste en perspective et un horizon qui s'incline : pose-toi le plus doucement, le plus
droit et le plus près du point d'aboutissement possible.

- **Bas** : tirer, le nez monte. **Haut** : pousser, le nez descend. **Gauche / Droite** :
  incliner, l'avion tourne.
- Sous 30 ft, le moteur passe au ralenti et **Gauche / Droite** deviennent le palonnier :
  aligne le nez sur l'axe de piste juste avant de toucher.
- **OK** : remise des gaz (recommencer).

Le **PAPI**, quatre feux en haut de l'écran, montre le plan de descente : deux blancs et deux
rouges sur le plan de 3°, plus de blancs trop haut, plus de rouges trop bas. La LED le répète :
verte sur le plan, rouge trop bas.

| Niveau | Conditions |
| --- | --- |
| **Calm day** | Pas de vent : apprendre l'image, environ 65 kt, arrondi à 30 ft en tirant doucement |
| **Crosswind** | Vent de travers régulier de 12 kt : voler en crabe, puis coup de palonnier à l'arrondi |
| **Gusty** | Vent de travers de 10 kt avec rafales et turbulence |
| **Short field** | Piste de 550 m : toucher tôt, dans le premier tiers, et lentement |

La note, sur 1000, tient compte de la vitesse verticale au toucher, du toucher dans la zone
prévue (de 150 à 450 m), de l'écart à l'axe et de l'alignement du nez. Les meilleurs scores
restent sur la carte SD (`touchdown.bin`).

## Slingshot

`slingshot.fap` : un jeu de réflexion sur l'assistance gravitationnelle. Lance une sonde
depuis la rampe carrée et atteins le cercle cible en courbant sa trajectoire autour des
planètes, avec le moins de carburant possible.

- **Grille des niveaux** : 12 niveaux, de *First light* à *Deep space*. Un niveau s'ouvre
  quand le précédent est gagné.
- **Visée** : **Gauche / Droite** tournent le lanceur (maintenir : plus vite), **Haut / Bas**
  règlent la puissance, **OK** lance. Les pointillés montrent le début de la trajectoire.
- **En vol** : **OK** donne une poussée dans le sens de la marche, quand le niveau en offre
  (3 de carburant). Un vol s'arrête au bout de 15 secondes.

Chaque planète attire la sonde selon l'inverse du carré de la distance. Une planète en orbite
bouge pendant qu'on vise : passe derrière elle au bon moment et elle projette la sonde en
avant, comme Jupiter avec Voyager. Le carburant, c'est la puissance du tir plus les poussées :
trois étoiles au par plus 2 ou moins. Le par est la plus petite puissance qui gagne, trouvée
par `emulator/tests/slingshot_test.py`, qui essaie tous les tirs et vérifie que chaque niveau
se gagne sans poussée. Les étoiles restent sur la carte SD (`slingshot.bin`).

## Thermal

`thermal.fap` : un variomètre pour le parapente, le delta ou le planeur, avec un capteur de
pression BMP280 (environ 3 euros) sur le connecteur GPIO. Quatre fils, sans soudure sur la
plupart des cartes : 3V3 (broche 9), GND (broche 18), SDA (broche 15), SCL (broche 16) ;
détails dans [Matériel](#matériel). Chaque écran s'explique sur le Flipper : maintenir **OK**
sur son entrée du menu, ou ouvrir **Guide**.

Le capteur mesure la pression de l'air 23 fois par seconde. La pression baisse d'environ
12 Pa par mètre de montée ; un filtre de Kalman transforme l'altitude bruitée en une vitesse
verticale lisse. Air qui monte : des bips, plus aigus et plus rapides quand ça monte fort.
Descente rapide : un son grave. La mesure et le journal de vol tournent sur tous les écrans ;
le son ne se fait entendre que dans Vario et Graph, et le réglage global **Sound** le coupe.

- **Vario** : la vitesse verticale en gros chiffres, avec une barre de −5 à +5 m/s ;
  l'altitude, la montée moyenne des 20 dernières secondes (la force de la thermique),
  l'altitude maximale, la température du capteur, les meilleure et pire vitesses verticales.
- **Graph** : les deux dernières minutes, un point par seconde : l'altitude en haut, la
  vitesse verticale en barres en dessous. Spiraler dans une thermique dessine un escalier
  qui monte.
- **Flight log** : **OK** lance ou arrête l'enregistrement, une ligne CSV par seconde (heure,
  altitude, vitesse verticale, pression, température) dans
  `SD Card/apps_data/flipverse/thermal_AAAAMMJJ_HHMM.csv`, qui s'ouvre dans n'importe quel
  tableur. L'enregistrement continue sur les autres écrans et s'arrête quand on quitte l'app.
- **Setup** : le QNH du jour (de l'aérodrome, du METAR ou d'une app météo), ou l'altitude du
  décollage, et Thermal en déduit le QNH ; le seuil des bips de montée (0,2 m/s) et celui du
  son de descente (−2 m/s) ; mètres ou pieds. Gardé dans `thermal.bin`.
- **Wiring** : le branchement, et ce que le Flipper trouve sur le bus.

**Un instrument de loisir** : garde ton vario et ton altimètre certifiés. Protège le capteur
du vent et du soleil, dans une petite boîte percée d'un trou. Vérifié par
`emulator/tests/thermal_test.py` : la compensation du BMP280 sur l'exemple de la fiche
technique et à travers le modèle de capteur de l'émulateur de 300 à 1100 hPa, l'atmosphère
standard et son inverse pour le QNH, le retard et le bruit du filtre de Kalman.

## Richter

`richter.fap` : un sismographe. Un accéléromètre MPU6050 (environ 3 euros) sur le connecteur
GPIO sent le sol bouger, 100 fois par seconde, lu par sa FIFO pour ne perdre aucune mesure.
Les mêmes quatre fils que Thermal : 3V3 (broche 9), GND (broche 18), SDA (broche 15), SCL
(broche 16) ; détails dans [Matériel](#matériel). Chaque écran s'explique sur le Flipper :
maintenir **OK** sur son entrée du menu, ou ouvrir **Guide**.

Visse ou colle le capteur au sol ou à un mur, loin des passages et des machines. Laisse le
Flipper allumé et immobile : le détecteur apprend d'abord le bruit de fond, puis il veille sur
tous les écrans.

- **Drum** : le tracé qui défile comme sur le tambour d'un sismographe, 12,8 secondes de
  large, un repère par seconde, gravité retirée. **Gauche / Droite** ou **OK** : axe X, Y, Z
  ou les trois. **Haut / Bas** : échelle fixe (**Bas** jusqu'au bout : échelle automatique).
  Le bandeau donne la pleine échelle en mg (millièmes de g).
- **Detector** : le détecteur STA/LTA des stations sismiques : l'énergie moyenne de la
  dernière seconde (STA) sur celle des 30 dernières secondes (LTA). Il se déclenche au-dessus
  du seuil (4 pour commencer ; plus bas, il attrape plus de pas), et le séisme se termine
  quand le rapport retombe sous 1,5. **Alarm** : bip, LED rouge et vibreur.
- **Events** : les 8 derniers séismes, du plus récent au plus ancien : l'intensité en chiffres
  romains, la date, l'accélération horizontale maximale en mg et en cm/s², la durée et la
  fréquence dominante. Chacun est ajouté à `richter.csv` sur la carte SD (heure de début,
  secondes, mg, Hz, intensité).
- **Level** : un niveau à bulle tiré de la gravité mesurée, inclinaison autour de X et de Y en
  degrés, pour poser le capteur à plat avant un long enregistrement.
- **Wiring** : le branchement, et ce que le Flipper trouve sur le bus.

**Pourquoi pas la magnitude de Richter ?** La magnitude demande la distance du séisme et des
instruments étalonnés dans plusieurs stations. Un seul capteur mesure ce que fait le sol là où
tu es : l'accélération maximale du sol (PGA), traduite en intensité sur l'échelle de Mercalli
(I à X) par la relation de Wald et al. (1999). III est ressenti à l'intérieur, V par presque
tout le monde, VII et plus abîme les bâtiments. Les pas et les portes font aussi trembler le
sol. Vérifié par `emulator/tests/richter_test.py` : les tranches d'intensité de l'échelle
ShakeMap de l'USGS, un détecteur qui reste muet pendant dix minutes de bruit et se déclenche
en moins d'une seconde sur un séisme synthétique.

## Becquerel

`becquerel.fap` : un compteur Geiger. Un module à tube Geiger-Müller (environ 25 euros, comme
la carte RadiationD avec un tube J305 ou M4011) sur le connecteur GPIO : le Flipper l'alimente
par sa sortie 5 V, compte ses impulsions sur la broche A7 avec une interruption, fait des
clics, et les traduit en débit de dose. Trois fils : 5V (broche 1), GND (broche 8), et la
sortie des impulsions vers A7 (broche 2), **à travers un pont diviseur si la sortie du module
est en 5 V** : les broches du Flipper sont prévues pour 3,3 V (voir [Matériel](#matériel)).
Chaque écran s'explique sur le Flipper : maintenir **OK** sur son entrée du menu, ou ouvrir
**Guide**.

Ouvrir Counter, History ou Dose allume la sortie 5 V et lance le comptage ; il continue sur
tous les écrans jusqu'à ce qu'on quitte l'app, ce qui l'éteint. Pendant le comptage,
Becquerel met aussi en pause la détection des modules d'extension (Settings > Expansion
Modules) : A7 partage sa ligne d'interruption avec l'UART RX (broche 14) qu'écoute cette
détection, et deux interruptions sur une même ligne font planter le Flipper. Ton réglage
revient quand tu quittes ; un module branché sur l'UART ne peut pas servir en même temps.

- **Counter** : les coups par minute sur la dernière minute (`est.` avant la première minute
  complète), le débit de dose en µSv/h et son incertitude statistique (environ 1 / √N :
  100 coups donnent ±10 %), sur une barre logarithmique. Le bruit de fond naturel est
  d'environ 0,05 à 0,3 µSv/h, selon les roches et l'altitude ; au-dessus de 1 µSv/h, c'est
  élevé. Un clic et un éclair vert à chaque coup ; LED rouge et bips au-dessus du seuil
  d'alarme.
- **History** : les coups en barres, par seconde sur la dernière minute ou par minute sur les
  deux dernières heures (**OK** bascule). Chaque minute est écrite dans `geiger.csv` sur la
  carte SD (date, coups par minute, µSv/h).
- **Dose** : la dose reçue depuis le début du comptage, comparée à des doses de la vie
  courante : une banane (0,1 µSv), une radio dentaire (5 µSv), un vol Paris-New York
  (40 µSv), un scanner du thorax (7 mSv). La dose annuelle d'origine naturelle est d'environ
  2 à 3 mSv.
- **Tube & alarm** : la sensibilité du tube, en coups par minute pour 1 µSv/h (césium 137) :
  J305 123, M4011 151, SBM-20 et STS-5 175, ou une valeur personnalisée tirée de la fiche
  technique ; le seuil d'alarme ; les clics et l'éclair de la LED. Gardé dans
  `becquerel.bin`.
- **Wiring** : le branchement et le niveau du signal.

**Un instrument de loisir** pour la radioactivité naturelle, pas un dosimètre : sa mesure
dépend du type et de l'énergie du rayonnement. N'ouvre jamais une source, ne mange jamais un
échantillon.

## Uplink

`uplink.fap` : les satellites radioamateurs. Quand ils passent, où pointer l'antenne, et
quelles fréquences régler sur la radio, corrigées de l'effet Doppler. Chaque écran s'explique
sur le Flipper : maintenir **OK** sur son entrée du menu, ou ouvrir **Guide**. Le lieu est la
**Home zone**.

Les satellites : l'ISS (relais vocal FM et APRS), SO-50, AO-91 et PO-101 (FM), RS-44, AO-07 et
FO-29 (transpondeurs linéaires, BLU et CW). Les fréquences viennent de l'AMSAT ; les
satellites vieillissent et changent : vérifie sur amsat.org avant un passage.

- **Satellites** : le prochain passage de chacun au-dessus de la Home zone, le temps avant
  son lever (AOS) et son élévation maximale ; les passages au-dessus de 30° sont les plus
  faciles. **OK** : Live.
- **Live: Doppler & antenna** : l'azimut sur une rose des vents (nord en haut) et l'élévation
  sur une barre, pour suivre le satellite avec l'antenne. RX : la fréquence à écouter
  maintenant ; TX : celle sur laquelle émettre pour que le satellite entende la sienne. Le
  décalage va de + (il approche) à − (il s'éloigne), jusqu'à 10 kHz sur 70 cm. Pour les
  satellites FM, les fréquences sont arrondies aux canaux de 5 kHz de la plupart des radios,
  et un bip court dit quand changer de canal (**OK** : fréquences exactes). Un bip long quand
  le satellite se lève.
- **Passes** : les passages des trois prochains jours et la trace de chacun dans le ciel
  (horizon sur le cercle, zénith au centre, nord en haut, un point là où il se lève).
- **Frequencies** : la montée, la descente et le sous-ton d'accès (CTCSS) de chaque satellite.
  LIN : transpondeur linéaire inverseur, milieu de la bande passante ; PKT : paquets APRS.

Les orbites sont calculées sur le Flipper avec SGP4 (`src/sat.c`, comme dans Space Shuttle), à
partir d'éléments intégrés à l'app et mis à jour chaque semaine dans les sources. Pour des
éléments plus récents, copie `tle_ham.txt` de la [release data](#mises-à-jour-automatiques)
(ou le `nasabare.txt` de l'AMSAT, renommé) dans `SD Card/apps_data/flipverse/`. Vérifié contre
PyEphem par `emulator/tests/uplink_test.py` : vitesse radiale à 5 m/s près (le décalage
Doppler), heures de passage à la seconde.

Émettre demande une licence de radioamateur, une radio bibande (VHF et UHF) et une petite
antenne à main, comme une Arrow ou une Yagi faite maison. Écouter ne demande pas de licence.

## Sonde Hunter

`sonde_hunter.fap` : les ballons-sondes météo. **Expérimental.** Deux fois par jour, des
centaines de stations lâchent une radiosonde qui mesure l'atmosphère jusqu'à 30 km et envoie
sa position GPS chaque seconde, entre 400 et 406 MHz. Puis le ballon éclate et la sonde
retombe sous un petit parachute : des chasseurs partent la retrouver. Sonde Hunter décode la
Vaisala RS41, la sonde la plus courante en Europe, avec la radio CC1101 et l'antenne du
Flipper : rien à brancher. Chaque écran s'explique sur le Flipper : maintenir **OK** sur son
entrée du menu, ou ouvrir **Guide**.

**Testé dans l'émulateur seulement**, contre une RS41 simulée (voir [Émulateur](#émulateur))
et les trames de `emulator/tests/rs41_test.py` : il faut une vraie sonde pour le confirmer.
Raconte-nous comment il s'en sort. La petite antenne entend une sonde haut dans le ciel à des
dizaines de km, une sonde posée à quelques centaines de mètres.

- **Receiver** : la fréquence, la force du signal et les trames décodées (numéro de série de
  la sonde, numéro de trame, une par seconde), avec un tic à chaque trame correcte.
  **Gauche / Droite** : 10 kHz (maintenir : plus vite). **Haut / Bas** : 1 MHz. **OK** :
  balayer de 400 à 406 MHz, le signal le plus fort apparaît comme un pic, et **OK** à nouveau
  s'y cale.
- **Track** : où est la sonde par rapport à toi : flèche et cap (nord en haut : tourne-toi
  pour que le haut du Flipper pointe vers le nord), distance, altitude, montée ou descente,
  vitesse à laquelle le vent l'emporte, et âge de la position.
- **Data** : tout ce qu'a dit la dernière trame : numéro de trame, heure GPS, latitude,
  longitude, altitude, satellites GPS, vitesses est, nord et verticale ; les trames décodées,
  l'altitude maximale, et BURST quand la sonde commence à tomber.
- **Landing** : le vent mesuré par la sonde pendant la montée (une barre par tranche de 2 km),
  et l'endroit où elle va tomber : elle monte à sa vitesse actuelle jusqu'à l'altitude
  d'éclatement de Setup, puis redescend sous son parachute à travers les mêmes vents, plus
  vite là où l'air est rare ; une fois qu'elle tombe, la descente mesurée prend le relais.
  La prévision s'affine à mesure que la sonde descend.
- **Setup** : ma position (la Home zone, ou une latitude et une longitude saisies ici),
  l'altitude d'éclatement (en général 25 à 35 km), la vitesse de chute au sol (5 m/s est
  typique pour une RS41), les bips de chasse (un bip par seconde, plus aigu quand le signal
  est plus fort). Gardé dans `sondehunter.bin`.

Ouvrir n'importe quel écran sauf Setup lance le récepteur ; les trames sont décodées sur tous
les écrans jusqu'à ce qu'on quitte l'app. Sous le capot : le préréglage 2-FSK 4800 bauds du
firmware avec un filtre de réception plus étroit, la capture asynchrone, et un décodeur
(`src/rs41.c`) qui cherche l'en-tête dans les deux polarités, retire le masque XOR, vérifie le
CRC des blocs 0x79, 0x7C et 0x7B, et transforme la position ECEF en latitude, longitude et
altitude (WGS84).

**Réception seulement.** Recevoir est légal dans la plupart des pays ; Sonde Hunter n'émet
jamais. N'entre pas sur un terrain privé pour récupérer une sonde, et rends-la au service
météo si son étiquette le demande. Heures de lancement et fréquences : SondeHub
(sondehub.org) et radiosondy.info ; en Belgique, Uccle lance vers 11 h et 23 h UTC.

## Matériel

Thermal, Richter et Becquerel ont besoin d'un petit module sur le connecteur GPIO du Flipper.
Sonde Hunter se sert de la radio du Flipper ; les autres apps n'ont besoin de rien.

| App | Module | Prix |
| --- | --- | --- |
| **Thermal** | Carte capteur de pression BMP280 ou BME280, en 3,3 V | environ 3 euros |
| **Richter** | Carte accéléromètre MPU6050 (GY-521) ; les cartes MPU6500 et MPU9250 marchent aussi | environ 3 euros |
| **Becquerel** | Module à tube Geiger-Müller, comme la carte RadiationD avec un tube J305 ou M4011 | environ 25 euros |
| **Sonde Hunter** | Aucun : la radio CC1101 intégrée et son antenne | |

Branchement, avec les numéros de broches imprimés sur le Flipper :

| Broche du Flipper | Thermal (BMP280) | Richter (MPU6050) | Becquerel (Geiger) |
| --- | --- | --- | --- |
| 1 (5V) | | | 5V ou VCC |
| 2 (A7) | | | sortie des impulsions (OUT, VIN ou INT) |
| 8 (GND) | | | GND |
| 9 (3V3) | VCC | VCC | |
| 15 (C1) | SDA | SDA | |
| 16 (C0) | SCL | SCL | |
| 18 (GND) | GND | GND | |

- **Adresses I2C** : BMP280 en 0x76 (SDO à GND) ou 0x77 (SDO à 3V3) ; sur les cartes qui ont
  une broche CSB, CSB à 3V3 choisit l'I2C. MPU6050 en 0x68 (AD0 à GND) ou 0x69 (AD0 à 3V3).
  Les apps essaient les deux adresses.
- **3,3 V seulement** : les broches du Flipper sont prévues pour 3,3 V. Alimente les capteurs
  par la broche 9 (3V3), pas par la broche 1, qui donne 5 V. Beaucoup de modules Geiger tirent
  leur sortie à 5 V : place un pont diviseur entre la sortie et A7, 10 kΩ de la sortie à A7 et
  20 kΩ de A7 à GND. Une sortie à collecteur ouvert peut aller directement sur A7 (le Flipper
  la tire vers le haut). Becquerel compte les fronts descendants.
- **Interruptions** : le STM32 n'a qu'une ligne d'interruption par numéro de broche (A7, B7,
  C7… partagent la ligne 7), et le firmware en tient déjà plusieurs : la ligne 3 (le bouton
  OK, donc B3 et C3), la ligne 6 (le bouton Down, donc A6), et la ligne 7 tant que Expansion
  Modules écoute l'USART (donc A7). Une app qui pose une interruption sur une ligne prise fait
  planter le Flipper (`furi_check failed`). Pour A7, appelle `expansion_disable()` avant et
  `expansion_enable()` après, comme Becquerel et l'exemple Hardware Tour.
- Thermal et Richter cherchent leur capteur chaque seconde et montrent ce qu'ils ont trouvé
  sur leur écran Wiring : on peut brancher un capteur app ouverte. Becquerel allume la sortie
  5 V (OTG) quand il commence à compter. En quittant, chaque app éteint ce qu'elle a allumé
  (sortie 5 V, interruption des impulsions, radio), relance la détection des modules
  d'extension et libère le bus.
- L'[émulateur](#émulateur) simule ces appareils : les apps s'essaient sans eux.

## Grand écran : le Deck

Un boîtier imprimé en 3D, avec un écran couleur de 3,5" et une ESP32-S3, se branche sur le
port GPIO du Flipper (broches 1, 11, 13 et 14 : 5 V, masse et l'USART). Chaque app Flipverse
y affiche son écran trois fois plus grand, en vert phosphore ou d'autres couleurs, et la
croix, OK et Retour du boîtier pilotent l'app exactement comme ceux du Flipper (appuis
courts, longs et répétés) ; les touches du Flipper continuent de marcher. Le bouton MODE, sur
le côté, reste dans le boîtier : couleurs, luminosité et style des pixels. Active-le avec
**Big screen** dans le menu principal de l'app :

| Valeur | Signification |
| --- | --- |
| OFF | Le port GPIO n'est pas utilisé |
| Wait | Le Flipper écoute, aucun boîtier n'a encore répondu. Rien n'est envoyé avant |
| ON | Le boîtier affiche l'écran de l'app et ses boutons la pilotent |
| Busy | Une autre app tient le port série : ferme-la, puis coupe et rallume Big screen |

Le choix est mémorisé avec les autres réglages. Tant que le lien est ouvert, le service
*Expansion Modules* est en pause et la sortie 5 V reste allumée (partagée avec le tube Geiger
de Becquerel : le dernier qui s'arrête l'éteint). Les capteurs de Thermal et Richter
(broches 9, 15, 16) et le tube de Becquerel (broche 2) peuvent rester branchés en même temps.

![Le Deck](deck/img/deck_front.png)

Pièces, impression, câblage, montage, firmware et protocole : [`deck/README.md`](deck/README.md).
L'[émulateur](#émulateur) a un Deck simulé sur son USART, avec ses boutons dans le panneau
Capteurs.

## Développement

### Organisation du dépôt

```text
flipverse/
├── application.fam         les apps : sources, icône, catégorie, version de chacune
├── VERSION                 version du projet (MAJEUR.MINEUR.CORRECTIF)
├── CHANGELOG.md            historique des versions
├── LICENSE                 licence MIT
├── AUTHORS.md              auteur, part écrite par Claude, contributions
├── THIRD_PARTY_NOTICES.md  code, polices et données d'autres auteurs
├── CONTRIBUTING.md         comment contribuer
├── src/                    code C des apps (voir le tableau ci-dessous)
├── icons/                  icônes 10 × 10 des apps (icon_<appid>.png)
├── data/                   fichiers pour la carte SD : tle.txt, tle_ham.txt, exemple de
│                           terminal.txt, tides/ (README.txt et Example.csv pour Marlin) ;
│                           tide_ports.json (constantes des ports européens de Marlin)
├── docs/                   fiche des apps et captures d'écran
├── emulator/               émulateur : runtime Flipper, matériel simulé, flipemu.py, page,
│                           exemples, tests
├── deck/                   boîtier grand écran : firmware ESP32, pièces 3D, aperçus, docs
├── tools/                  update_tle.py (TLE), gen_stars.py (étoiles), gen_moon.py (séries
│                           de la Lune), gen_elements.py (éléments), gen_motors.py (moteurs
│                           de fusée), gen_tides.py et tide_model.py (constantes et
│                           prédiction des marées), tides.py (tables de marée), version.py
│                           (versions)
├── .editorconfig           réglages des éditeurs (UTF-8, LF, indentation)
└── .github/                workflows (build, release, update-data), modèles d'issue et de PR,
                            Dependabot
```

### Organisation du code

Chaque fichier de `src/` commence par un en-tête : son rôle et les apps qui le compilent.

| Fichier | Rôle | Apps |
| --- | --- | --- |
| `app.h` | En-tête unique : modes, état de chaque écran, menus, modules, prototypes | toutes |
| `main.c` | Glue Flipper : écran, timer, son, LED, vibreur, carte SD, réglages, reprise de l'ancien dossier, fichiers de données (`hh_append_data_file`, `hh_read_data_lines`, `hh_list_data_dir` pour lister un sous-dossier des données), clic du compteur Geiger (`hh_click`) | toutes |
| `core.c` | Moteur de menu et aiguillage des modes | toutes |
| `deck.c`, `deck.h` | Grand écran : envoie chaque image au boîtier Deck, rejoue ses boutons comme des touches | toutes |
| `deck_proto.h` | Protocole série du grand écran, partagé avec le firmware du boîtier (`deck/firmware`) | toutes |
| `help.c` | Écrans d'aide : texte replié et défilant, ouvert depuis le menu (maintenir OK) | toutes |
| `help_<appid>.c` | Textes d'aide de Space Shuttle, de Marlin et des dix apps de Squawk à Sonde Hunter (`help_none.c` : les apps qui n'en ont pas encore) | chacune de ces apps |
| `gfx.c` | Thème, rectangles rognés, gros texte, sprites, tramage, framebuffer, mini terminal | toutes |
| `zones.c` | Fuseaux horaires, heure d'été, calendrier, coordonnées des villes | toutes |
| `app_flippywood.c` | Point d'entrée, menus et modules de Flippywood | Flippywood |
| `app_skywave.c` | Point d'entrée et menu de Skywave | Skywave |
| `app_space_shuttle.c` | Point d'entrée, menus et modules de Space Shuttle | Space Shuttle |
| `app_marlin.c` | Point d'entrée et menu de Marlin | Marlin |
| `app_afterglow.c` | Point d'entrée, menus et modules d'Afterglow | Afterglow |
| `app_chronoflip.c` | Point d'entrée et menu de Chronoflip | Chronoflip |
| `app_ohm_sweet_ohm.c` | Point d'entrée et menu d'Ohm Sweet Ohm | Ohm Sweet Ohm |
| `props.c` | Accessoires de film | Flippywood |
| `boot.c` | Simulateur de boot (moteur de script + bureau) | Flippywood |
| `onset.c` | Clap, timelapse, filtre ND, profondeur de champ | Flippywood |
| `tools.c` | Outils : bandeau, champs, formats, séries E, réglages `tools.bin` ; réglages des apps plus récentes dans leur propre fichier (`prefs_open`, `prefs_touch`, `prefs_background`, `prefs_flush`) | toutes sauf Skywave, Afterglow et Chronoflip |
| `bench.c` | Code couleur, résistance de LED, pont diviseur, NE555, bases | Ohm Sweet Ohm |
| `radio.c` | Stations ondes courtes : données, grilles horaires, sons simulés, récepteur, décodeur, fiches | Skywave |
| `sat.c` | Calculs orbitaux : TLE, SGP4, repères, Soleil, recherche des passages | Space Shuttle, Uplink |
| `space.c` | Traceur de satellites (carte, données, passages, ciel, globe) | Space Shuttle |
| `astro.c` | Planètes, heure de Mars, Voyager | Space Shuttle |
| `moon.c` | Lune et Soleil précis, parallaxe, nouvelles et pleines lunes, éclipses avec circonstances locales | Space Shuttle |
| `moon_terms.inc` | Termes périodiques de la Lune et du Soleil, ajustés sur PyEphem par `tools/gen_moon.py` | Space Shuttle |
| `eclipse.c` | Écrans Eclipses et Moon tracker | Space Shuttle |
| `orbit.c` | Orbit lab : orbite, transfert de Hohmann, équation de la fusée | Space Shuttle |
| `worldmap.c` | Masques terre / mer de la carte et du globe | Space Shuttle |
| `tle_builtin.inc` | TLE intégrés, générés par `tools/update_tle.py` | Space Shuttle |
| `docking.c` | Jeu d'amarrage | Space Shuttle |
| `marine.c` | Marées : le modèle belge, le modèle harmonique générique des ports européens (le même que `tools/tide_model.py`), le choix du port, les tables de marée de la carte SD ; profondeur, cap et distance | Marlin |
| `nav.c` | Cap à suivre, vitesse-temps-distance, feux, mouillage, Beaufort | Marlin |
| `tide_table.inc` | Constantes harmoniques des marées des ports belges | Marlin |
| `tide_ports.inc` | Constantes de marée des 73 ports européens, générées par `tools/gen_tides.py` (adaptées de TICON-3, `MIT AND CC-BY-4.0`) | Marlin |
| `savers.c` | Écrans de veille rétro (étoiles, pluie de code, tuyaux, labyrinthe, disquettes) | Afterglow |
| `demo.c` | Écrans de veille démoscène (logo, vie, feu, tunnel, plasma, Lissajous) | Afterglow |
| `ships.c` | Écrans de veille spatiaux (fusée, hyperespace, vaisseau, amarrage) | Afterglow |
| `app_sextant.c` | Point d'entrée et menu de Sextant | Sextant |
| `sextant.c` | Étoiles, méridienne, horloge astro, étoiles filantes | Sextant |
| `celestial.c` | Calculs du ciel sans affichage : temps sidéral, précession, Soleil, réfraction, dépression, Lune (testés contre PyEphem) | Sextant |
| `stars.inc` | Les 57 étoiles de navigation et Polaris, générées par `tools/gen_stars.py` | Sextant |
| `clocks.c` | Horloges, chronomètre, Pomodoro, calendrier | Chronoflip |
| `sky.c` | Lune et soleil (phase, lever, coucher, golden hour) | Flippywood, Space Shuttle, Marlin, Sextant, Chronoflip |
| `app_squawk.c`, `squawk.c` | Point d'entrée et menus ; triangle des vitesses, vent de travers, vitesses, carburant, atmosphère, alphabet OACI, transpondeur, signaux lumineux | Squawk |
| `aero.c` | Formules de l'aviation sans affichage : triangle des vitesses, composantes du vent sur une piste, atmosphère standard OACI, altitude-pression et altitude-densité, vitesse vraie (testées) | Squawk, Liftoff |
| `app_mendeleev.c`, `mendeleev.c` | Point d'entrée et menu ; tableau périodique et fiche d'élément, masse molaire, constantes, convertisseur d'unités | Mendeleev |
| `elements.c` | Tableau périodique sans affichage : disposition, données des éléments, masse molaire d'une formule (testés) | Mendeleev |
| `elements.inc` | Les 118 éléments, générés par `tools/gen_elements.py` | Mendeleev |
| `app_liftoff.c`, `liftoff.c` | Point d'entrée et menu ; moteurs, apogée, parachute, sécurité, compte à rebours | Liftoff |
| `rocket.c` | Vol d'une fusée sans affichage : courbes de poussée, vol vertical jusqu'à l'apogée, classes et distances de sécurité de la NAR (testés) | Liftoff |
| `motors.inc` | 13 moteurs certifiés et leurs courbes de poussée, générés par `tools/gen_motors.py` | Liftoff |
| `app_touchdown.c`, `touchdown.c` | Point d'entrée et menu ; le jeu d'atterrissage | Touchdown |
| `app_slingshot.c`, `slingshot.c` | Point d'entrée et menu ; grille des niveaux, visée, vol, étoiles | Slingshot |
| `sling.c` | Physique du jeu sans affichage : niveaux, planètes fixes ou en orbite, intégration de la sonde (chaque niveau résolu par les tests) | Slingshot |
| `hw.c` | Connecteur GPIO : bus I2C externe (pris et rendu à chaque appel), sortie 5 V (OTG) et pause d'Expansion, comptées pour que le grand écran et Becquerel les partagent | toutes |
| `app_thermal.c`, `thermal.c` | Point d'entrée et menu ; vario, graphique, journal de vol, réglages, branchement | Thermal |
| `bmp280.c` | Pilote du BMP280 / BME280 (I2C) | Thermal |
| `vario.c` | Altitude d'après la pression et le QNH, filtre de Kalman de la vitesse verticale | Thermal |
| `app_richter.c`, `richter.c` | Point d'entrée et menu ; tambour, détecteur, séismes, niveau, branchement | Richter |
| `mpu6050.c` | Pilote du MPU6050 (I2C, FIFO à 100 Hz) | Richter |
| `seismo.c` | Sismographe sans affichage : gravité et mouvement, détecteur STA/LTA, accélération maximale, intensité de Mercalli (testés) | Richter |
| `app_becquerel.c`, `becquerel.c` | Point d'entrée et menu ; compteur, historique, dose, tube, branchement ; impulsions sur A7 comptées par une interruption | Becquerel |
| `app_uplink.c`, `uplink.c` | Point d'entrée et menu ; satellites, pointage et Doppler en direct, passages, fréquences | Uplink |
| `tle_ham.inc` | TLE intégrés des satellites radioamateurs, générés par `tools/update_tle.py` | Uplink |
| `app_sonde_hunter.c`, `sonde.c` | Point d'entrée et menu ; récepteur et balayage de la bande, suivi, données, point de chute, réglages ; réception Sub-GHz asynchrone | Sonde Hunter |
| `rs41.c` | Décodeur RS41 sans affichage : recherche de l'en-tête, masque XOR, blocs à CRC, ECEF vers WGS84 (testé) | Sonde Hunter |

Chaque écran est un **module** (`enter`, `tick`, `draw`, `input`) déclaré dans `app.h` et
branché dans le `app_*.c` de son app. Le timer appelle `tick` 20 fois par seconde
(`HH_TICK_MS` = 50 ms). Chaque `app_*.c` a aussi trois crochets : `app_init` (une fois au
lancement, après la lecture des réglages communs), `app_background` (à chaque tick, quel que
soit l'écran : les capteurs et les journaux de Thermal, Richter et Becquerel, le décodeur de
Sonde Hunter) et `app_exit` (en quittant : coupe le matériel et enregistre les réglages en
attente).

Quelques recettes :

- **Ajouter une machine au simulateur de boot** : un tableau `BootStep` dans `src/boot.c` et
  une ligne de menu dans `src/app_flippywood.c`.
- **Ajouter une app à l'écosystème** : un `src/app_<appid>.c` (menus, modules et les trois
  crochets), ses textes d'aide dans `src/help_<appid>.c` (ou `src/help_none.c`), une icône
  `icons/icon_<appid>.png` et un bloc `App(...)` dans `application.fam` avec
  `fap_category="Flipverse"`. Ses réglages vont dans leur propre fichier avec `prefs_open`
  (`src/tools.c`). L'émulateur, les tests et les releases la prennent automatiquement.
- **Donner le grand écran à une nouvelle app** : `src/deck.c` et `src/hw.c` dans ses
  `sources` de `application.fam` (sans eux, `main.c` ne se lie pas) et
  `{"Big screen", ActDeck, 0}` dans son menu principal. Les boutons du boîtier prennent le
  même chemin que les touches du Flipper : tous les écrans de l'app y répondent sans rien
  écrire de plus. Pour des couleurs par défaut à elle sur le boîtier, ajoute le titre de son
  menu à `APP_DEFAULTS` dans `deck/firmware/src/main.cpp`.
- **Ajouter une ville** : une ligne au tableau `zones` de `src/zones.c` (avec ses
  coordonnées) et `ZONE_COUNT` dans `src/app.h`.
- **Mettre à jour une grille radio** : les tableaux `sched_…` en haut de `src/radio.c`.
- **Suivre d'autres satellites** : la liste `SATELLITES` de `tools/update_tle.py` (Space
  Shuttle) ; pour Uplink, la liste `HAM` du même fichier et la table des fréquences en haut de
  `src/uplink.c`, dans le même ordre.
- **Changer les moteurs de Liftoff** ou **les données des éléments de Mendeleev** : la liste
  `MOTORS` de `tools/gen_motors.py` (qui lit thrustcurve.org), ou `tools/gen_elements.py` (il
  faut `pip install mendeleev`), puis le lancer.
- **Changer le catalogue d'étoiles** : la liste `STARS` de `tools/gen_stars.py`, puis le
  lancer (il faut PyEphem).
- **Changer les ports européens de Marlin** : la liste `PORTS` de `tools/gen_tides.py`
  (région, nom, position du marégraphe, code de la station IOC), puis le lancer (il faut
  `pip install numpy`). Il télécharge TICON-3 sur PANGAEA et les observations de l'IOC dans
  `.cache/tides`, que git ignore, et écrit `src/tide_ports.inc` et `data/tide_ports.json`.
  `tools/tide_model.py` est la prédiction commune en Python, avec les mêmes formules que le
  code C.

Les fonctions du firmware marquées `-` dans `api_symbols.csv` (comme `atof` ou `abs`) ne
sont pas disponibles pour une app : les utiliser donne l'erreur « Missing Imports » au
lancement, même si la compilation réussit.

### Compiler

Avec [ufbt](https://pypi.org/project/ufbt/), pour le firmware Momentum :

```sh
pip install ufbt
ufbt update --index-url=https://up.momentum-fw.dev/firmware/directory.json
ufbt                                  # les dix-huit .fap arrivent dans dist/
ufbt launch APPID=space_shuttle       # compile, envoie et lance une app (Flipper en USB)
```

Pour le firmware officiel, lance simplement `ufbt update` à la place de la deuxième ligne ;
pour Unleashed, `ufbt update --index-url=https://up.unleashedflip.com/directory.json`.

Sans rien installer : le workflow `build.yml` compile les `.fap` pour les trois firmwares à
chaque push. Ils se
téléchargent dans l'onglet **Actions** du dépôt, section *Artifacts*.

### Émulateur

`emulator/` fait tourner des apps Flipper Zero hors du Flipper, à partir de **leur propre
code C** : les apps Flipverse, et n'importe quelle autre app qui a un `application.fam`. Le
code est compilé contre un runtime qui fait ce que fait le firmware : threads furi, files de
messages, mutex et timers, la GUI avec view ports, ViewDispatcher, SceneManager et les modules
habituels, notifications, carte SD, dialogues. Chaque app fait tourner sa vraie boucle
`main`, et l'écran est dessiné avec u8g2 et les cinq polices du firmware, au pixel près.

**Dans un navigateur** : une page autonome au style des affiches Flipverse, avec l'appareil
(écran, croix directionnelle, Retour ; clavier : flèches, Entrée, Échap), l'appui long et la
répétition comme sur le Flipper, le son, la LED, le vibreur, le journal de l'app, une horloge
réglable (jusqu'à × 3600) et une carte SD éditable. Un `.wasm` fait par `flipemu.py` se
dépose dessus.

```sh
sudo apt install clang lld wasi-libc binaryen gcc-multilib "libclang-rt-$(clang -dumpversion | cut -d. -f1)-dev-wasm32"   # une fois
python3 emulator/build.py        # crée emulator/dist/flipverse-emulator.html
```

Sans rien installer : chaque push produit la page dans l'onglet **Actions** (artifact
`flipverse-emulator`), et chaque release la joint à ses fichiers.

**Ta propre app** : `emulator/flipemu.py` prend n'importe quel dossier d'app, comme ufbt.

```sh
python3 emulator/flipemu.py serve chemin/vers/mon_app   # http://localhost:8000, recompilée et rechargée à chaque sauvegarde
python3 emulator/flipemu.py build chemin/vers/mon_app   # une page et un .wasm à partager
python3 emulator/flipemu.py run chemin/vers/mon_app ok down shot:menu.png   # natif, sanitizers, captures
```

Trois apps d'exemple dans `emulator/examples/` (Hello Flipper, Widgets Tour, Hardware Tour)
servent de modèles pour démarrer ; la CI les compile aussi avec ufbt.

**Matériel** : le connecteur GPIO et la radio sont simulés, registre par registre : un capteur
de pression BMP280 qui suit un planeur dans les thermiques, un accéléromètre MPU6050 secoué
de temps en temps par un séisme, un tube Geiger sur A7 (quand la sortie 5 V est allumée) et
une radiosonde RS41 en vol. Dès qu'une app y touche, un panneau **Capteurs** apparaît dans la
page, avec des curseurs, des interrupteurs et les mesures en direct ; l'exécution native prend
des étapes `sim:CLÉ=VALEUR` (`sim:cpm=500`, `sim:unplug=1`). Hardware Tour montre l'API :
scanner I2C, interrupteur 5 V, compteur d'impulsions par interruption.

**Tests** : `python3 emulator/build.py --test` compile chaque source comme ufbt (32 bits,
`-Werror`), lance chaque `emulator/tests/*_test.py` (les calculs des apps contre des
références : PyEphem pour Sextant, Space Shuttle et Uplink avec `pip install ephem`, la table
de l'OACI pour Squawk, des masses molaires publiées, les impulsions certifiées des moteurs,
chaque niveau de Slingshot résolu, la fiche technique du BMP280, l'échelle ShakeMap, des
trames RS41, les marées de Marlin contre `tools/tide_model.py`), fait tourner chaque app en
natif avec AddressSanitizer et UBSan sous des appuis au hasard, en débranchant le matériel
simulé en cours de route, et vérifie que WebAssembly et natif dessinent des images
identiques. `python3 emulator/screens.py` régénère ensuite les captures de `docs/screens/`.

Tout le reste (API prise en charge, limites, architecture, API de runtime.js) est dans
[emulator/README.fr.md](emulator/README.fr.md) ([in English](emulator/README.md)).

### Versions et releases

Le projet suit le [versionnage sémantique](https://semver.org/lang/fr/) :
`MAJEUR.MINEUR.CORRECTIF`. On augmente MAJEUR quand un changement casse quelque chose
(format des réglages, fichiers de la carte SD), MINEUR pour une nouveauté (un écran, une
app, une station), CORRECTIF pour une correction.

- **Une seule version pour toutes les apps**, dans le fichier `VERSION`. `fap_version`, dans
  `application.fam`, en reprend `MAJEUR.MINEUR` (le firmware n'accepte que deux nombres).
- Chaque changement visible est noté dans la section **[Non publié]** de
  [CHANGELOG.md](CHANGELOG.md), au fil de l'eau.
- `python3 tools/version.py check` vérifie que tout concorde. La CI le lance à chaque push.

Branches : **`dev`** pour le développement, **`main`** pour le code publié. Les versions
sont des tags `vX.Y.Z` posés sur `main`.

Publier une version :

```sh
python3 tools/version.py release minor     # ou major, patch, ou un numéro : 0.9.0
git commit -am "release: v0.10.0"
# fusionner dev dans main (pull request), puis sur main :
git tag -a v0.10.0 -m "Flipverse 0.10.0"
git push origin v0.10.0
```

`tools/version.py release` met à jour `VERSION` et `application.fam`, puis transforme la
section [Non publié] du CHANGELOG en section datée. Le tag déclenche `release.yml`, qui
vérifie la version, compile les `.fap` et l'émulateur, et crée la release GitHub avec les
notes du CHANGELOG.

Pousser le tag n'est pas obligatoire : quand `main` reçoit un `VERSION` qui n'a pas encore
de release, `release.yml` la publie quand même et crée le tag `vX.Y.Z` sur ce commit de
`main`. Fusionner `dev` dans `main` après `tools/version.py release` suffit alors.

### Mises à jour automatiques

Le Flipper n'a pas d'accès à internet : l'automatisation se fait sur GitHub, et il reste à
copier les fichiers sur la carte SD.

| Workflow | Quand | Ce qu'il fait |
| --- | --- | --- |
| `build.yml` | Chaque push et pull request | Vérifie la version, compile les `.fap` pour chaque firmware, teste les apps dans l'émulateur, publie l'émulateur en artifact |
| `release.yml` | Tag `vX.Y.Z`, ou push sur `main` dont le `VERSION` n'a pas encore de release (il crée alors le tag) | Publie la release : un pack pour la carte SD et un jeu de `.fap` par firmware, `tle.txt`, émulateur, notes du CHANGELOG |
| `deck.yml` | Push et pull requests qui touchent `deck/` ou `src/deck_proto.h` | Compile le firmware du Deck (écrans 3,5" et 2,8") et exporte ses pièces 3D en artifacts |
| `update-data.yml` | Chaque lundi, ou **Actions** > *Weekly data update* > *Run workflow* | Télécharge les TLE à jour (`tools/update_tle.py`) : sur CelesTrak pour Space Shuttle, enregistrés dans `data/tle.txt` et `src/tle_builtin.inc` ; dans le `nasabare.txt` de l'AMSAT (à défaut, le groupe amateur de CelesTrak) pour Uplink, enregistrés dans `data/tle_ham.txt` et `src/tle_ham.inc`. Puis recompile pour chaque firmware et remet à jour la release `data` |

Liens stables vers les données de la semaine, à garder en favori sur le téléphone :
[`…/releases/download/data/tle.txt`](https://github.com/dafreshtouch/flipverse/releases/download/data/tle.txt),
[`…/releases/download/data/tle_ham.txt`](https://github.com/dafreshtouch/flipverse/releases/download/data/tle_ham.txt) et
[`…/releases/download/data/space_shuttle-momentum.fap`](https://github.com/dafreshtouch/flipverse/releases/download/data/space_shuttle-momentum.fap)
(`-official` et `-unleashed` pour les autres firmwares, de même pour `uplink-<firmware>.fap`). `tle.txt` et `tle_ham.txt` vont dans
`SD Card/apps_data/flipverse/`, les `.fap` dans `SD Card/apps/Flipverse/`.

Les marées, les planètes, Mars et Voyager n'ont pas besoin de mise à jour. Les grilles radio
se mettent à jour à la main, par une modification du dépôt ; la compilation suit
automatiquement.

## Dépannage

Si le Flipper affiche « Not enough RAM » au lancement, redémarre-le puis relance l'app : la
mémoire libre se fragmente à l'usage.

Si le « Dark Mode » global de Momentum est activé, les couleurs sont inversées par le
firmware : règle alors **Theme** sur l'autre valeur.

## Licence et crédits

Flipverse est un logiciel libre, sous [licence MIT](LICENSE) : tu peux l'utiliser, le
modifier et le redistribuer, y compris dans un projet commercial, en gardant la mention de
copyright. Chaque fichier source porte son identifiant de licence
(`SPDX-License-Identifier: MIT` ; `MIT AND CC-BY-4.0` pour `src/tide_ports.inc`, dont les
constantes de marée sont adaptées de TICON-3).

- **Auteur** : dafreshtouch, titulaire des droits.
- **Écrit avec Claude** (Anthropic), sous la direction de l'auteur : code, outils et
  documentation. Le détail est dans [AUTHORS.md](AUTHORS.md).
- **Travaux d'autres auteurs** : u8g2 (BSD 2 clauses) et les cinq polices du Flipper dans
  l'émulateur, le masque terre / mer de global-land-mask (MIT), et les sources des calculs
  et des données (SGP4, marées, planètes, horaires radio, catalogue d'étoiles, essaims
  d'étoiles filantes). Les constantes de marée des ports européens de Marlin viennent de
  TICON-3 (Hart-Davis, Dettmering, Seitz 2022, DGFI-TUM, CC BY 4.0,
  doi:10.1594/PANGAEA.951610), avec des observations de l'IOC Sea Level Station Monitoring
  Facility (VLIZ / UNESCO-IOC, doi:10.14284/482). Licences et mentions dans
  [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
- **Contribuer** : [CONTRIBUTING.md](CONTRIBUTING.md).

Flipper Zero est une marque de Flipper Devices Inc. Flipverse est un projet indépendant,
sans lien avec Flipper Devices.
