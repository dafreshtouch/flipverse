# Flippywood

[![Build](https://github.com/dafreshtouch/flippywood/actions/workflows/build.yml/badge.svg?branch=dev)](https://github.com/dafreshtouch/flippywood/actions/workflows/build.yml)
[![Version](https://img.shields.io/badge/version-0.9.0-ff8c28)](CHANGELOG.md)
[![Licence MIT](https://img.shields.io/badge/licence-MIT-1b130b)](LICENSE)
![Flipper Zero](https://img.shields.io/badge/Flipper%20Zero-Momentum%20%7C%20officiel-1b130b)

Cinq apps Flipper Zero (`.fap`) : de faux écrans pour les tournages, des démarrages de
vieilles machines et une encyclopédie des signaux radio mythiques ; des écrans de veille
rétro, démoscène et spatiaux ; un traceur ISS, des outils d'astronomie et des horloges de
geek ; un jeu d'amarrage spatial ; des outils de marée pour la côte belge. Tout est dessiné en
1 bit, 128 × 64, et calculé sur le Flipper, sans internet.

Pour les essayer sans Flipper : l'**émulateur** fait tourner le vrai code des apps dans un
navigateur (voir [Émulateur](#émulateur)).

## Sommaire

- [Les apps](#les-apps)
- [Installation](#installation)
- [Réglages et carte SD](#réglages-et-carte-sd)
- [Commandes](#commandes)
- [Grand écran : Flippywood Deck](#grand-écran--flippywood-deck)
- Apps en détail : [Flippywood](#flippywood-1) · [FW Screensavers](#fw-screensavers) ·
  [FW Space & Clock](#fw-space--clock) · [FW Docking](#fw-docking) · [FW Marine](#fw-marine)
- [Développement](#développement) : [dépôt](#organisation-du-dépôt) ·
  [code](#organisation-du-code) · [compilation](#compiler) · [émulateur](#émulateur) ·
  [versions et releases](#versions-et-releases) · [mises à jour automatiques](#mises-à-jour-automatiques)
- [Dépannage](#dépannage)
- [Licence et crédits](#licence-et-crédits)

## Les apps

Le projet est découpé en cinq apps pour rester léger en mémoire. Elles s'installent
ensemble ou séparément et partagent la même version (voir [CHANGELOG.md](CHANGELOG.md)).

| App | Fichier | Menu du Flipper | Sections | Mémoire |
| --- | --- | --- | --- | --- |
| **Flippywood** | `flippywood.fap` | Apps > Tools | Movie props, Boot simulator, Shortwave radio | ≈ 46 Ko |
| **FW Screensavers** | `flippywood_savers.fap` | Apps > Tools | Retro, Demoscene, Space | ≈ 28 Ko |
| **FW Space & Clock** | `flippywood_space.fap` | Apps > Tools | Space, Clocks & tools | ≈ 64 Ko |
| **FW Docking** | `flippywood_docking.fap` | Apps > Games | Jeu d'amarrage, trois niveaux | ≈ 14 Ko |
| **FW Marine** | `flippywood_marine.fap` | Apps > Tools | Marées, profondeur, cap et distance, lune, soleil | ≈ 40 Ko |

| Section | Écrans |
| --- | --- |
| **Movie props** | Hacker terminal, Access granted, Access denied, Countdown, Download bar |
| **Boot simulator** | PC BIOS, DOS prompt, 8-bit BASIC, Unix console, Desktop 1990 |
| **Shortwave radio** | 30 stations avec leurs horaires, par catégorie : Russian markers, Numbers stations, Time signals, Ham & utility, Cold War legends (ou toutes) |
| **Retro** | Starfield, Code rain, Pipes, 3D maze, Flying floppies |
| **Demoscene** | Bouncing logo, Game of life, Fire, Tunnel, Plasma, Lissajous |
| **Space** (écrans de veille) | Rocket launch, Hyperspace, Starship, Docking |
| **Space** (outils) | ISS tracker, Planets, Mars clock, Voyager, Moon phase, Earth globe |
| **Clocks & tools** | Binary clock, Nixie clock, Flip clock, Analog clock, Stopwatch, Pomodoro, Calendar, Moon phase, Sun & golden hour |
| **FW Docking** | Easy (line up), Normal (6 axes), Hard (drift + fuel) |
| **FW Marine** | Tide table, Tide curve, Depth & draft, Springs & neaps, Course & distance, Moon phase, Sun & golden hour |

Des captures d'écran et une fiche par app (pour la charte graphique et la promo) sont dans
[docs/APPS.md](docs/APPS.md) et [docs/screens/](docs/screens/).

## Installation

1. Télécharge les `.fap` de la dernière version dans les
   [releases](https://github.com/dafreshtouch/flippywood/releases/latest). En attendant la
   première release, ils sont dans l'onglet **Actions** (dernier run de *Build*, section
   *Artifacts*).
2. Copie-les sur la carte SD du Flipper (application mobile Flipper en Bluetooth, qFlipper,
   ou lecteur de carte SD) : `SD Card/apps/Tools/` pour Flippywood, FW Screensavers,
   FW Space & Clock et FW Marine, `SD Card/apps/Games/` pour FW Docking.
3. Lance-les depuis `Apps > Tools` ou `Apps > Games`.

Les `.fap` sont compilés pour le firmware **Momentum**. Un `.fap` doit correspondre à la
version de l'API du firmware installé : si le Flipper affiche une erreur de version d'API au
lancement, mets le firmware à jour ou [recompile](#compiler) (aussi pour le firmware
officiel).

## Réglages et carte SD

Réglages dans le menu principal de chaque app : **Sound** (bips et vibreur, à couper pendant
une prise son), **Theme** (Dark = texte allumé sur écran éteint, Light = l'inverse),
**Big screen** (le boîtier grand écran, voir [Flippywood Deck](#grand-écran--flippywood-deck)) et
**Home zone** (la ville où se trouve le Flipper, voir
[Horloge binaire et fuseaux horaires](#horloge-binaire-et-fuseaux-horaires) ; FW Screensavers
et FW Docking n'en ont pas besoin). Les réglages sont **partagés par les cinq apps** : la
ville choisie dans l'une vaut pour les autres.

Le rétroéclairage reste allumé tant que l'app est ouverte.

Tous les fichiers sont dans `SD Card/apps_data/flippywood/` :

| Fichier | Rôle | Créé par |
| --- | --- | --- |
| `settings.bin` | Son, thème, Home zone, réglages du compte à rebours, du Pomodoro et de l'horloge binaire | Les apps, à la fermeture |
| `marine.bin` | Réglages de FW Marine : port, niveau de référence, tirant d'eau, sonde, pied de pilote, déclinaison, trajet et vitesse | FW Marine |
| `terminal.txt` | Texte personnalisé du Hacker terminal (facultatif) | Toi, voir [Movie props](#movie-props) |
| `tle.txt` | Éléments orbitaux à jour pour l'ISS tracker (facultatif) | Toi ou la [mise à jour hebdomadaire](#mises-à-jour-automatiques) |

## Commandes

| Écran | Touches |
| --- | --- |
| Partout | **Retour** : revenir au menu (quitter depuis le menu principal) |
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
| ISS tracker | **Gauche / Droite** : satellite. **Haut / Bas** : carte → données → passages → ciel → globe. **OK** : zoom ×2 (carte), passage suivant (passages, ciel), centrer sur la Home zone ou sur le satellite (globe) |
| Planets | **Haut / Bas** : système solaire / ciel de ce soir. **Gauche / Droite** : avancer ou reculer dans le temps (maintenir pour défiler). **OK** : planètes intérieures / extérieures, ou retour à aujourd'hui |
| Voyager | **Gauche / Droite / OK** : Voyager 1 ou 2 |
| Rocket launch, Docking | **OK** : recommencer |
| Hyperspace | **OK** : sauter tout de suite |
| Starship | **Flèches** : faire tourner le vaisseau. **OK** : facettes / fil de fer |
| Shortwave radio | **Gauche / Droite** : station précédente / suivante. **OK** : couper / remettre le son. **Bas** : récepteur → décodeur → horaires → fiche ; dans les horaires et la fiche, **Haut / Bas** font défiler le texte, puis passent à la vue voisine |

## Flippywood

`flippywood.fap`, rangée dans `Apps > Tools`.

### Movie props

Des écrans qui passent bien en plan serré : terminal de piratage qui tape tout seul (ou au
rythme où l'acteur martèle les touches), ACCESS GRANTED, ACCESS DENIED, compte à rebours et
barre de téléchargement. Les textes sont en anglais, par convention de cinéma.

**Texte du terminal personnalisé.** Pour coller au scénario d'un film, crée le fichier
`SD Card/apps_data/flippywood/terminal.txt` : une ligne de texte par ligne, 21 caractères
maximum, 32 lignes maximum, sans accents. Le terminal les tape dans l'ordre, en boucle.
Exemple : [data/terminal_example.txt](data/terminal_example.txt).

### Boot simulator

Le démarrage de machines imaginaires : PC BIOS avec test mémoire, invite DOS, ordinateur
8 bits en BASIC, console Unix, puis un bureau des années 90. **OK** rejoue la séquence.

### Shortwave radio

Une petite encyclopédie des signaux radio célèbres, présentée comme un récepteur de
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

#### Horaires des stations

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

## FW Screensavers

`flippywood_savers.fap`, rangée dans `Apps > Tools`. Tous les écrans tournent tout seuls ;
**OK** relance l'animation.

### Retro

- **Starfield** : voyage dans les étoiles, **Haut / Bas** règle la vitesse.
- **Code rain** : pluie de caractères façon film de hackers.
- **Pipes** : des tuyaux qui se construisent jusqu'à remplir l'écran.
- **3D maze** : promenade dans un labyrinthe en fil de fer.
- **Flying floppies** : des disquettes qui traversent l'écran.

### Demoscene

- **Bouncing logo** : le logo FLIPPYWOOD rebondit et change de style à chaque bord. Quand il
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

## FW Space & Clock

`flippywood_space.fap`, rangée dans `Apps > Tools`. Tout est calculé sur le Flipper, sans
internet, à partir de l'horloge et de la **Home zone**.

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
d'autres satellites, crée le fichier `SD Card/apps_data/flippywood/tle.txt` et colle-y des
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

### Earth globe

La Terre tourne, éclairée comme en ce moment, avec la position réelle de l'ISS et son orbite.

### Horloge binaire et fuseaux horaires

L'horloge du Flipper donne l'heure locale, sans notion de fuseau. Règle donc **Home zone**
dans le menu principal sur la ville dont ton Flipper affiche l'heure (Brussels par défaut) :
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

## FW Docking

`flippywood_docking.fap`, rangée dans `Apps > Games`. Amarre ta capsule au port d'une station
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

## FW Marine

`flippywood_marine.fap`, rangée dans `Apps > Tools`. Tout est calculé sur le Flipper, sans internet.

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
- **Moon phase** et **Sun & golden hour** : les écrans de FW Space & Clock.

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

## Grand écran : Flippywood Deck

Un boîtier à imprimer en 3D, avec un écran couleur de 3,5" et une ESP32-S3, se branche sur le
port GPIO du Flipper. Les apps Flippywood y affichent leur écran trois fois plus grand, en
vert phosphore ou dans d'autres couleurs, et ses boutons pilotent l'app. Active-le avec
**Big screen** dans le menu principal de l'app.

![Flippywood Deck](deck/img/deck_front.png)

Matériel, pièces à imprimer, câblage, montage et firmware : [`deck/README.md`](deck/README.md).

## Développement

### Organisation du dépôt

```text
flippywood/
├── application.fam         les cinq apps : sources, icône, catégorie, version de chacune
├── VERSION                 version du projet (MAJEUR.MINEUR.CORRECTIF)
├── CHANGELOG.md            historique des versions
├── LICENSE                 licence MIT
├── AUTHORS.md              auteur, part écrite par Claude, contributions
├── THIRD_PARTY_NOTICES.md  code, polices et données d'autres auteurs
├── CONTRIBUTING.md         comment contribuer
├── src/                    code C des apps (voir le tableau ci-dessous)
├── icons/                  icônes 10 × 10 des apps
├── data/                   fichiers pour la carte SD : tle.txt, exemple de terminal.txt
├── docs/                   fiche des apps et captures d'écran
├── emulator/               émulateur web et natif, tests
├── deck/                   boîtier grand écran : firmware ESP32, pièces 3D, documentation
├── tools/                  update_tle.py (TLE), version.py (versions)
└── .github/workflows/      build.yml, release.yml, update-data.yml, deck.yml
```

### Organisation du code

Chaque fichier de `src/` commence par un en-tête : son rôle et les apps qui le compilent.

| Fichier | Rôle | Apps |
| --- | --- | --- |
| `app.h` | En-tête unique : modes, état de chaque écran, menus, modules, prototypes | toutes |
| `main.c` | Glue Flipper : écran, timer, son, LED, vibreur, carte SD, réglages | toutes |
| `core.c` | Moteur de menu et aiguillage des modes | toutes |
| `gfx.c` | Thème, rectangles rognés, gros texte, sprites, tramage, framebuffer, mini terminal | toutes |
| `zones.c` | Fuseaux horaires, heure d'été, calendrier, coordonnées des villes | toutes |
| `app_flippywood.c` | Point d'entrée, menus et modules de Flippywood | Flippywood |
| `app_savers.c` | Point d'entrée, menus et modules de FW Screensavers | FW Screensavers |
| `app_space.c` | Point d'entrée, menus et modules de FW Space & Clock | FW Space & Clock |
| `app_docking.c` | Point d'entrée et menu de FW Docking | FW Docking |
| `app_marine.c` | Point d'entrée et menu de FW Marine | FW Marine |
| `props.c` | Accessoires de film | Flippywood |
| `boot.c` | Simulateur de boot (moteur de script + bureau) | Flippywood |
| `radio.c` | Stations ondes courtes : données, grilles horaires, sons simulés, récepteur, décodeur, fiches | Flippywood |
| `savers.c` | Écrans de veille rétro (étoiles, pluie de code, tuyaux, labyrinthe, disquettes) | FW Screensavers |
| `demo.c` | Écrans de veille démoscène (logo, vie, feu, tunnel, plasma, Lissajous) | FW Screensavers |
| `ships.c` | Écrans de veille spatiaux (fusée, hyperespace, vaisseau, amarrage) | FW Screensavers |
| `clocks.c` | Horloges et outils, lune et soleil | FW Space & Clock, FW Marine |
| `sat.c` | Calculs orbitaux : TLE, SGP4, repères, Soleil, recherche des passages | FW Space & Clock |
| `space.c` | Traceur de satellites (carte, données, passages, ciel, globe) | FW Space & Clock |
| `astro.c` | Planètes, heure de Mars, Voyager | FW Space & Clock |
| `worldmap.c` | Masques terre / mer de la carte et du globe | FW Space & Clock |
| `tle_builtin.inc` | TLE intégrés, générés par `tools/update_tle.py` | FW Space & Clock |
| `docking.c` | Jeu d'amarrage | FW Docking |
| `marine.c` | Marées, profondeur, cap et distance | FW Marine |
| `tide_table.inc` | Constantes harmoniques des marées | FW Marine |
| `deck.c`, `deck.h` | Grand écran : envoi de l'écran au boîtier Flippywood Deck, touches du boîtier | toutes |
| `deck_proto.h` | Protocole série du grand écran, partagé avec le firmware du boîtier | toutes |

Chaque écran est un **module** (`enter`, `tick`, `draw`, `input`) déclaré dans `app.h` et
branché dans le `app_*.c` de son app. Le timer appelle `tick` 20 fois par seconde
(`HH_TICK_MS` = 50 ms).

Quelques recettes :

- **Ajouter une machine au simulateur de boot** : un tableau `BootStep` dans `src/boot.c` et
  une ligne de menu dans `src/app_flippywood.c`.
- **Ajouter une ville** : une ligne au tableau `zones` de `src/zones.c` (avec ses
  coordonnées) et `ZONE_COUNT` dans `src/app.h`.
- **Mettre à jour une grille radio** : les tableaux `sched_…` en haut de `src/radio.c`.
- **Suivre d'autres satellites** : la liste `SATELLITES` de `tools/update_tle.py`.
- **Donner le grand écran à une nouvelle app** : `src/deck.c` dans ses `sources` de
  `application.fam` (sans lui, `main.c` ne se lie pas) et `{"Big screen", ActDeck, 0}` dans
  son menu principal. Les touches du boîtier passent alors par le même chemin que celles du
  Flipper : chaque écran de l'app y répond sans rien ajouter. Pour des couleurs par défaut
  propres à l'app sur le boîtier, ajoute son titre de menu à `APP_DEFAULTS` dans
  `deck/firmware/src/main.cpp`.

Les fonctions du firmware marquées `-` dans `api_symbols.csv` (comme `atof` ou `abs`) ne
sont pas disponibles pour une app : les utiliser donne l'erreur « Missing Imports » au
lancement, même si la compilation réussit.

### Compiler

Avec [ufbt](https://pypi.org/project/ufbt/), pour le firmware Momentum :

```sh
pip install ufbt
ufbt update --index-url=https://up.momentum-fw.dev/firmware/directory.json
ufbt                                  # les cinq .fap arrivent dans dist/
ufbt launch APPID=flippywood_space    # compile, envoie et lance une app (Flipper en USB)
```

Pour le firmware officiel, lance simplement `ufbt update` à la place de la deuxième ligne.

Sans rien installer : le workflow `build.yml` compile les `.fap` à chaque push. Ils se
téléchargent dans l'onglet **Actions** du dépôt, section *Artifacts*.

### Émulateur

`emulator/` fait tourner les cinq apps hors du Flipper, à partir du **vrai code de `src/`** :
la liste des fichiers vient de `application.fam`, et `src/main.c` est réutilisé tel quel
(réglages, carte SD, son). Seule la couche Flipper est remplacée : l'écran est dessiné avec
u8g2 et les cinq polices du firmware, au pixel près.

**Dans un navigateur** : une page HTML autonome, avec l'écran, la croix directionnelle et
Retour (clavier : flèches, Entrée, Échap), l'appui long et la répétition comme sur le
Flipper, le son, la LED, le vibreur, une horloge réglable (heure choisie, accélérée jusqu'à
× 3600) et une carte SD éditable (`terminal.txt`, `tle.txt`…).

```sh
sudo apt install clang lld wasi-libc libclang-rt-18-dev-wasm32   # une fois (Debian, Ubuntu)
python3 emulator/build.py        # crée emulator/dist/flippywood-emulator.html
```

Sans rien installer : chaque push produit la page dans l'onglet **Actions** (artifact
`flippywood-emulator`), et chaque release la joint à ses fichiers.

**En natif, pour tester** : chaque app compilée avec AddressSanitizer et UBSan, pilotée par
un script de touches, qui enregistre des captures PNG.

```sh
python3 emulator/build.py --test     # test de fumée des cinq apps (appuis aléatoires)
emulator/build/native/flippywood_space --time "2026-12-24 21:00:00" ok ok wait:40 shot:iss.png
```

Étapes du script : `up`, `down`, `left`, `right`, `ok`, `back` (appui court), `long:ok`,
`hold:right:2000`, `wait:20` (ticks de 50 ms), `shot:fichier.png`, `fuzz:500`, `restart`.
Le détail est en tête de `emulator/native/run.c` ; l'architecture dans
[emulator/README.md](emulator/README.md).

### Versions et releases

Le projet suit le [versionnage sémantique](https://semver.org/lang/fr/) :
`MAJEUR.MINEUR.CORRECTIF`. On augmente MAJEUR quand un changement casse quelque chose
(format des réglages, fichiers de la carte SD), MINEUR pour une nouveauté (un écran, une
app, une station), CORRECTIF pour une correction.

- **Une seule version pour les cinq apps**, dans le fichier `VERSION`. `fap_version`, dans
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
git tag -a v0.10.0 -m "Flippywood 0.10.0"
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
| `release.yml` | Tag `vX.Y.Z` | Publie la release : `.fap`, `tle.txt`, émulateur, notes du CHANGELOG |
| `deck.yml` | Push touchant `deck/` ou le protocole | Compile le firmware du boîtier grand écran et exporte ses pièces 3D en artifacts |
| `update-data.yml` | Chaque lundi, ou **Actions** > *Weekly data update* > *Run workflow* | Télécharge les TLE à jour sur CelesTrak (`tools/update_tle.py`), les enregistre dans `data/tle.txt` et `src/tle_builtin.inc`, recompile et remet à jour la release `data` |

Liens stables vers les données de la semaine, à garder en favori sur le téléphone :
[`…/releases/download/data/tle.txt`](https://github.com/dafreshtouch/flippywood/releases/download/data/tle.txt) et
[`…/releases/download/data/flippywood_space.fap`](https://github.com/dafreshtouch/flippywood/releases/download/data/flippywood_space.fap).
`tle.txt` va dans `SD Card/apps_data/flippywood/`, les `.fap` dans `SD Card/apps/`.

Les marées, les planètes, Mars et Voyager n'ont pas besoin de mise à jour. Les grilles radio
se mettent à jour à la main, par une modification du dépôt ; la compilation suit
automatiquement.

## Dépannage

Si le Flipper affiche « Not enough RAM » au lancement, redémarre-le puis relance l'app : la
mémoire libre se fragmente à l'usage.

Si le « Dark Mode » global de Momentum est activé, les couleurs sont inversées par le
firmware : règle alors **Theme** sur l'autre valeur.

## Licence et crédits

Flippywood est un logiciel libre, sous [licence MIT](LICENSE) : tu peux l'utiliser, le
modifier et le redistribuer, y compris dans un projet commercial, en gardant la mention de
copyright. Chaque fichier source porte son identifiant de licence
(`SPDX-License-Identifier: MIT`).

- **Auteur** : dafreshtouch, titulaire des droits.
- **Écrit avec Claude** (Anthropic), sous la direction de l'auteur : code, outils et
  documentation. Le détail est dans [AUTHORS.md](AUTHORS.md).
- **Travaux d'autres auteurs** : u8g2 (BSD 2 clauses) et les cinq polices du Flipper dans
  l'émulateur, le masque terre / mer de global-land-mask (MIT), et les sources des calculs
  (SGP4, marées, planètes, horaires radio). Licences et mentions dans
  [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
- **Contribuer** : [CONTRIBUTING.md](CONTRIBUTING.md).

Flipper Zero est une marque de Flipper Devices Inc. Flippywood est un projet indépendant,
sans lien avec Flipper Devices.
