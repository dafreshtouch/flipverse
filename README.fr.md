# Flipverse

[English](README.md) · **Français**

[![Build](https://github.com/dafreshtouch/flipverse/actions/workflows/build.yml/badge.svg?branch=dev)](https://github.com/dafreshtouch/flipverse/actions/workflows/build.yml)
[![Version](https://img.shields.io/badge/version-0.9.0-ff8c28)](CHANGELOG.md)
[![Licence MIT](https://img.shields.io/badge/licence-MIT-1b130b)](LICENSE)
![Flipper Zero](https://img.shields.io/badge/Flipper%20Zero-Momentum%20%7C%20officiel-1b130b)

**Flipverse** est un écosystème d'apps pour Flipper Zero : une app par domaine, avec un nom
qui dit ce qu'elle fait. Le cinéma avec **Flippywood**, la radio avec **Skywave**, l'espace
avec **Space Shuttle**, la mer avec **Marlin**, le ciel et la navigation astronomique avec
**Sextant**, les écrans de veille avec **Afterglow**, les horloges avec **Chronoflip** et
l'électronique avec **Ohm Sweet Ohm**. Tout est dessiné en
1 bit, 128 × 64, et calculé sur le Flipper, sans internet.

Les apps s'installent ensemble ou une par une, se rangent dans le même dossier
(`Apps > Flipverse`) et partagent leurs réglages. Pour les essayer sans Flipper,
l'**émulateur** fait tourner leur vrai code dans un navigateur, et il fait aussi tourner
**ta propre app Flipper** (voir [Émulateur](#émulateur)).

## Sommaire

- [Les apps](#les-apps) · [Installation](#installation) · [Réglages et carte SD](#réglages-et-carte-sd) · [Commandes](#commandes)
- Apps en détail : [Flippywood](#flippywood) · [Skywave](#skywave) ·
  [Space Shuttle](#space-shuttle) · [Marlin](#marlin) · [Sextant](#sextant) ·
  [Afterglow](#afterglow) · [Chronoflip](#chronoflip) · [Ohm Sweet Ohm](#ohm-sweet-ohm)
- [Développement](#développement) : [dépôt](#organisation-du-dépôt) ·
  [code](#organisation-du-code) · [compilation](#compiler) · [émulateur](#émulateur) ·
  [versions et releases](#versions-et-releases) · [mises à jour automatiques](#mises-à-jour-automatiques)
- [Dépannage](#dépannage) · [Licence et crédits](#licence-et-crédits)

## Les apps

Une app par domaine, pour que chacune reste légère en mémoire et qu'on installe seulement
ce qui sert. Elles partagent le même moteur, les mêmes réglages et la même version (voir
[CHANGELOG.md](CHANGELOG.md)).

| App | Domaine | Fichier | Contenu | .fap |
| --- | --- | --- | --- | --- |
| **Flippywood** | Cinéma | `flippywood.fap` | Faux écrans de film, démarrages rétro, clap numérique, timelapse, filtre ND, profondeur de champ, golden hour | 52 Ko |
| **Skywave** | Radio | `skywave.fap` | 30 stations ondes courtes mythiques : récepteur, décodeur, horaires, fiches | 57 Ko |
| **Space Shuttle** | Espace | `space_shuttle.fap` | Traceur ISS et passages, planètes, heure de Mars, Voyager, lune, globe, jeu d'amarrage | 90 Ko |
| **Marlin** | Mer | `marlin.fap` | Marées de la côte belge et de l'Escaut, profondeur, vives-eaux, cap et distance, cap à suivre, portée des feux, mouillage, Beaufort, lune, soleil | 62 Ko |
| **Sextant** | Ciel | `sextant.fap` | 57 étoiles de navigation et Polaris avec carte du ciel, latitude par la méridienne, horloge astro, étoiles filantes, lune | 48 Ko |
| **Afterglow** | Écrans de veille | `afterglow.fap` | 15 écrans de veille rétro, démoscène et spatiaux | 46 Ko |
| **Chronoflip** | Horloges | `chronoflip.fap` | Horloges binaire, Nixie, à palettes, analogique, chronomètre, Pomodoro, calendrier, lune, soleil | 37 Ko |
| **Ohm Sweet Ohm** | Électronique | `ohm_sweet_ohm.fap` | Code couleur des résistances, résistance de LED, pont diviseur, NE555, bases | 28 Ko |

La dernière colonne donne la taille du fichier compilé pour Momentum. Des captures d'écran
et une fiche par app (pour la charte graphique et la promo) sont dans
[docs/APPS.md](docs/APPS.md) et [docs/screens/](docs/screens/).

## Installation

**Tout l'écosystème** : télécharge `flipverse-X.Y.Z-sd-card.zip` dans la
[dernière release](https://github.com/dafreshtouch/flipverse/releases/latest) et décompresse-le à la racine de la carte SD du
Flipper. Il contient `apps/Flipverse/` (les huit apps) et `apps_data/flipverse/tle.txt`
(les orbites à jour pour Space Shuttle).

**Une app** : télécharge seulement son `.fap` dans la release et copie-le dans
`SD Card/apps/Flipverse/` (application mobile Flipper en Bluetooth, qFlipper, ou lecteur de
carte SD).

Les apps apparaissent dans `Apps > Flipverse`. En attendant la première release, les `.fap`
sont dans l'onglet **Actions** du dépôt (dernier run de *Build*, section *Artifacts*).

Les `.fap` sont compilés pour le firmware **Momentum**. Un `.fap` doit correspondre à la
version de l'API du firmware installé : si le Flipper affiche une erreur de version d'API au
lancement, mets le firmware à jour ou [recompile](#compiler) (aussi pour le firmware
officiel).

## Réglages et carte SD

Réglages dans le menu de chaque app : **Sound** (bips et vibreur, à couper pendant une prise
son), **Theme** (Dark = texte allumé sur écran éteint, Light = l'inverse) et **Home zone** (la
ville où se trouve le Flipper, voir [Horloge binaire et fuseaux
horaires](#horloge-binaire-et-fuseaux-horaires) ; Afterglow et Ohm Sweet Ohm n'en ont pas
besoin). Les réglages sont **partagés par toutes les apps** : la ville choisie dans l'une vaut
pour les autres.

Le rétroéclairage reste allumé tant que l'app est ouverte.

Tous les fichiers sont dans `SD Card/apps_data/flipverse/` :

| Fichier | Rôle | Créé par |
| --- | --- | --- |
| `settings.bin` | Son, thème, Home zone, réglages du compte à rebours, du Pomodoro et de l'horloge binaire | Les apps, à la fermeture |
| `marine.bin` | Réglages de Marlin : port, niveau de référence, tirant d'eau, sonde, pied de pilote, déclinaison, trajet et vitesse | Marlin |
| `tools.bin` | Numéros du clap, méridienne et valeurs des outils de Flippywood, d'Ohm Sweet Ohm et de la navigation de Marlin | Flippywood, Ohm Sweet Ohm, Sextant, Marlin |
| `terminal.txt` | Texte personnalisé du Hacker terminal (facultatif) | Toi, voir [Movie props](#movie-props) |
| `tle.txt` | Éléments orbitaux à jour pour Space Shuttle (facultatif) | Toi, le pack SD ou la [mise à jour hebdomadaire](#mises-à-jour-automatiques) |

Avant Flipverse (version 0.8), ce dossier s'appelait `apps_data/flippywood/`. Au premier
lancement, les apps recopient ses fichiers dans `apps_data/flipverse/`, sans rien écraser ;
l'ancien dossier peut ensuite être supprimé.

## Commandes

| Écran | Touches |
| --- | --- |
| Partout | **Retour** : revenir au menu (quitter depuis le menu principal) |
| Menu de Marlin et de Space Shuttle | **Maintenir OK** sur une entrée : son guide, ce que montre l'écran et comment s'en servir (**Haut / Bas** défilement, **Gauche / Droite** page, **OK** ouvre l'écran). L'entrée **Guide** explique l'app |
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
| Noon sight, outils de navigation et d'électronique | **Haut / Bas** : champ. **Gauche / Droite** : valeur (maintenir pour aller plus vite) |
| Meteor showers | **Gauche / Droite** : essaim. **OK** : le prochain |
| Shortwave radio | **Gauche / Droite** : station précédente / suivante. **OK** : couper / remettre le son. **Bas** : récepteur → décodeur → horaires → fiche ; dans les horaires et la fiche, **Haut / Bas** font défiler le texte, puis passent à la vue voisine |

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
qui ignore les bancs de sable, les chenaux, le trafic et les courants. L'outil ne remplace ni
les tables officielles ni les cartes marines.

### Ports

| Ports | Ce qui est calculé | Écart avec les tables officielles |
| --- | --- | --- |
| Nieuwpoort, Oostende, Zeebrugge | Heures et hauteurs, courbe complète (49 composantes harmoniques) | ≈ 4 min et 4-5 cm d'écart type ; au pire 18 min et 13 cm (janvier et juin 2025) |
| Blankenberge | Idem, interpolé entre Oostende et Zeebrugge | non comparé |
| Vlissingen, Prosperpolder, Antwerpen | Heures et hauteurs déduites de Zeebrugge (ports rattachés), courbe en demi-sinusoïdes | ≈ 5-7 min et 5 cm d'écart type ; au pire 28 min et 13 cm (janvier 2025, le mois qui a servi au réglage) |
| Terneuzen, Hansweert, Dunkerque, Gravelines, Calais, Boulogne | **Heure de la pleine mer seulement**, par l'écart moyen officiel avec Antwerpen ou Oostende | approximatif : l'écart réel varie de quelques dizaines de minutes |

Pour les ports rattachés, le réglage ne repose que sur janvier 2025 ; un contrôle sur trois
jours de juin à Antwerpen donne jusqu'à 17 minutes et 15 cm d'écart. Pour la dernière ligne,
il n'y a ni hauteur, ni courbe, ni calcul de profondeur : je n'ai pas trouvé de constantes
de marée librement utilisables pour la Zélande intérieure et la côte française.

### Écrans

- **Tide table** : pleines et basses mers du jour, heure locale, et le niveau actuel avec le
  sens de la marée. **Gauche / Droite** : port. **Haut / Bas** : jour. **OK** : aujourd'hui.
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

Dans les écrans de marée, **OK long** change le niveau de référence : **LAT** (zéro des cartes
marines, par défaut ; renommé ALAT en 2026) ou **TAW** (comme les tables grand public). Le
calcul de profondeur travaille toujours par rapport au zéro des cartes.

### Méthode

Nieuwpoort, Oostende, Zeebrugge : prédiction harmonique à 49 composantes, avec les constantes
publiées pour ces marégraphes (« Harmonic tidal predictions », Infrastructuur in het
Leefmilieu 1/99, analyses 1978-1996), puis calées sur les tables officielles de janvier et
juin 2025 : niveau moyen ajusté, onde annuelle réduite de moitié, deux petites ondes
retournées, une onde très incertaine écartée. Vlissingen, Prosperpolder, Antwerpen : pour la
pleine mer et la basse mer, décalage en temps et hauteur calculés à partir de la marée de
Zeebrugge (relations linéaires ajustées sur les Getijtafels 2025). Les autres ports : écarts
moyens de pleine mer publiés dans les Getijtafels de la Vlaamse Hydrografie.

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
├── data/                   fichiers pour la carte SD : tle.txt, exemple de terminal.txt
├── docs/                   fiche des apps et captures d'écran
├── emulator/               émulateur : runtime Flipper, flipemu.py, page, exemples, tests
├── tools/                  update_tle.py (TLE), gen_stars.py (étoiles), gen_moon.py (séries de la Lune), version.py (versions)
├── .editorconfig           réglages des éditeurs (UTF-8, LF, indentation)
└── .github/                workflows (build, release, update-data), modèles d'issue et de PR,
                            Dependabot
```

### Organisation du code

Chaque fichier de `src/` commence par un en-tête : son rôle et les apps qui le compilent.

| Fichier | Rôle | Apps |
| --- | --- | --- |
| `app.h` | En-tête unique : modes, état de chaque écran, menus, modules, prototypes | toutes |
| `main.c` | Glue Flipper : écran, timer, son, LED, vibreur, carte SD, réglages, reprise de l'ancien dossier | toutes |
| `core.c` | Moteur de menu et aiguillage des modes | toutes |
| `help.c` | Écrans d'aide : texte replié et défilant, ouvert depuis le menu (maintenir OK) | toutes |
| `help_marlin.c`, `help_space_shuttle.c` | Textes d'aide de Marlin et de Space Shuttle (`help_none.c` : les apps qui n'en ont pas encore) | Marlin, Space Shuttle |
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
| `tools.c` | Outils : bandeau, champs, formats, séries E, réglages `tools.bin` | Flippywood, Ohm Sweet Ohm, Sextant, Marlin |
| `bench.c` | Code couleur, résistance de LED, pont diviseur, NE555, bases | Ohm Sweet Ohm |
| `radio.c` | Stations ondes courtes : données, grilles horaires, sons simulés, récepteur, décodeur, fiches | Skywave |
| `sat.c` | Calculs orbitaux : TLE, SGP4, repères, Soleil, recherche des passages | Space Shuttle |
| `space.c` | Traceur de satellites (carte, données, passages, ciel, globe) | Space Shuttle |
| `astro.c` | Planètes, heure de Mars, Voyager | Space Shuttle |
| `moon.c` | Lune et Soleil précis, parallaxe, nouvelles et pleines lunes, éclipses avec circonstances locales | Space Shuttle |
| `moon_terms.inc` | Termes périodiques de la Lune et du Soleil, ajustés sur PyEphem par `tools/gen_moon.py` | Space Shuttle |
| `eclipse.c` | Écrans Eclipses et Moon tracker | Space Shuttle |
| `orbit.c` | Orbit lab : orbite, transfert de Hohmann, équation de la fusée | Space Shuttle |
| `worldmap.c` | Masques terre / mer de la carte et du globe | Space Shuttle |
| `tle_builtin.inc` | TLE intégrés, générés par `tools/update_tle.py` | Space Shuttle |
| `docking.c` | Jeu d'amarrage | Space Shuttle |
| `marine.c` | Marées, profondeur, cap et distance | Marlin |
| `nav.c` | Cap à suivre, vitesse-temps-distance, feux, mouillage, Beaufort | Marlin |
| `tide_table.inc` | Constantes harmoniques des marées | Marlin |
| `savers.c` | Écrans de veille rétro (étoiles, pluie de code, tuyaux, labyrinthe, disquettes) | Afterglow |
| `demo.c` | Écrans de veille démoscène (logo, vie, feu, tunnel, plasma, Lissajous) | Afterglow |
| `ships.c` | Écrans de veille spatiaux (fusée, hyperespace, vaisseau, amarrage) | Afterglow |
| `app_sextant.c` | Point d'entrée et menu de Sextant | Sextant |
| `sextant.c` | Étoiles, méridienne, horloge astro, étoiles filantes | Sextant |
| `celestial.c` | Calculs du ciel sans affichage : temps sidéral, précession, Soleil, réfraction, dépression, Lune (testés contre PyEphem) | Sextant |
| `stars.inc` | Les 57 étoiles de navigation et Polaris, générées par `tools/gen_stars.py` | Sextant |
| `clocks.c` | Horloges, chronomètre, Pomodoro, calendrier | Chronoflip |
| `sky.c` | Lune et soleil (phase, lever, coucher, golden hour) | Flippywood, Space Shuttle, Marlin, Sextant, Chronoflip |

Chaque écran est un **module** (`enter`, `tick`, `draw`, `input`) déclaré dans `app.h` et
branché dans le `app_*.c` de son app. Le timer appelle `tick` 20 fois par seconde
(`HH_TICK_MS` = 50 ms).

Quelques recettes :

- **Ajouter une machine au simulateur de boot** : un tableau `BootStep` dans `src/boot.c` et
  une ligne de menu dans `src/app_flippywood.c`.
- **Ajouter une app à l'écosystème** : un `src/app_<appid>.c` (menus et modules), une icône
  `icons/icon_<appid>.png` et un bloc `App(...)` dans `application.fam` avec
  `fap_category="Flipverse"`. L'émulateur, les tests et les releases la prennent
  automatiquement.
- **Ajouter une ville** : une ligne au tableau `zones` de `src/zones.c` (avec ses
  coordonnées) et `ZONE_COUNT` dans `src/app.h`.
- **Mettre à jour une grille radio** : les tableaux `sched_…` en haut de `src/radio.c`.
- **Suivre d'autres satellites** : la liste `SATELLITES` de `tools/update_tle.py`.
- **Changer le catalogue d'étoiles** : la liste `STARS` de `tools/gen_stars.py`, puis le
  lancer (il faut PyEphem).

Les fonctions du firmware marquées `-` dans `api_symbols.csv` (comme `atof` ou `abs`) ne
sont pas disponibles pour une app : les utiliser donne l'erreur « Missing Imports » au
lancement, même si la compilation réussit.

### Compiler

Avec [ufbt](https://pypi.org/project/ufbt/), pour le firmware Momentum :

```sh
pip install ufbt
ufbt update --index-url=https://up.momentum-fw.dev/firmware/directory.json
ufbt                                  # les huit .fap arrivent dans dist/
ufbt launch APPID=space_shuttle       # compile, envoie et lance une app (Flipper en USB)
```

Pour le firmware officiel, lance simplement `ufbt update` à la place de la deuxième ligne.

Sans rien installer : le workflow `build.yml` compile les `.fap` à chaque push. Ils se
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

Deux apps d'exemple dans `emulator/examples/` (Hello Flipper, Widgets Tour) servent de modèles
pour démarrer ; la CI les compile aussi avec ufbt.

**Tests** : `python3 emulator/build.py --test` compile chaque source comme ufbt (32 bits,
`-Werror`), vérifie les calculs du ciel de Sextant contre PyEphem (`pip install ephem`), fait
tourner chaque app en natif avec AddressSanitizer et UBSan sous des appuis au hasard, et
vérifie que WebAssembly et natif dessinent des images identiques. `python3 emulator/screens.py`
régénère ensuite les captures de `docs/screens/`.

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

### Mises à jour automatiques

Le Flipper n'a pas d'accès à internet : l'automatisation se fait sur GitHub, et il reste à
copier les fichiers sur la carte SD.

| Workflow | Quand | Ce qu'il fait |
| --- | --- | --- |
| `build.yml` | Chaque push et pull request | Vérifie la version, compile les `.fap`, teste les apps dans l'émulateur, publie l'émulateur en artifact |
| `release.yml` | Tag `vX.Y.Z` | Publie la release : pack pour la carte SD, `.fap`, `tle.txt`, émulateur, notes du CHANGELOG |
| `update-data.yml` | Chaque lundi, ou **Actions** > *Weekly data update* > *Run workflow* | Télécharge les TLE à jour sur CelesTrak (`tools/update_tle.py`), les enregistre dans `data/tle.txt` et `src/tle_builtin.inc`, recompile et remet à jour la release `data` |

Liens stables vers les données de la semaine, à garder en favori sur le téléphone :
[`…/releases/download/data/tle.txt`](https://github.com/dafreshtouch/flipverse/releases/download/data/tle.txt) et
[`…/releases/download/data/space_shuttle.fap`](https://github.com/dafreshtouch/flipverse/releases/download/data/space_shuttle.fap).
`tle.txt` va dans `SD Card/apps_data/flipverse/`, les `.fap` dans `SD Card/apps/Flipverse/`.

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
(`SPDX-License-Identifier: MIT`).

- **Auteur** : dafreshtouch, titulaire des droits.
- **Écrit avec Claude** (Anthropic), sous la direction de l'auteur : code, outils et
  documentation. Le détail est dans [AUTHORS.md](AUTHORS.md).
- **Travaux d'autres auteurs** : u8g2 (BSD 2 clauses) et les cinq polices du Flipper dans
  l'émulateur, le masque terre / mer de global-land-mask (MIT), et les sources des calculs
  et des données (SGP4, marées, planètes, horaires radio, catalogue d'étoiles, essaims
  d'étoiles filantes). Licences et mentions dans
  [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
- **Contribuer** : [CONTRIBUTING.md](CONTRIBUTING.md).

Flipper Zero est une marque de Flipper Devices Inc. Flipverse est un projet indépendant,
sans lien avec Flipper Devices.
