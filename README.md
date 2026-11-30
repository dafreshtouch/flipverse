# Flippywood

Cinq apps Flipper Zero (.fap) : de faux écrans pour les tournages, des démarrages de
vieilles machines et une encyclopédie des signaux radio mythiques ; des écrans de veille
rétro, démoscène et spatiaux ; un traceur ISS, des outils d'astronomie et des horloges de
geek. Tout est dessiné en 1 bit, 128 × 64.

## Contenu

Le projet est découpé en cinq apps pour rester léger en mémoire. Elles s'installent
ensemble ou séparément.

| App | Fichier | Sections | Mémoire |
| --- | --- | --- | --- |
| **Flippywood** | `flippywood.fap` | Movie props, Boot simulator, Shortwave radio | ≈ 46 Ko |
| **FW Screensavers** | `flippywood_savers.fap` | Retro, Demoscene, Space | ≈ 28 Ko |
| **FW Space & Clock** | `flippywood_space.fap` | Space, Clocks & tools | ≈ 64 Ko |
| **FW Docking** | `flippywood_docking.fap` | Jeu d'amarrage (dans `Apps > Games`) | ≈ 14 Ko |
| **FW Marine** | `flippywood_marine.fap` | Marées (côte belge, Escaut, ports voisins), profondeur selon le tirant d'eau, cap et distance, lune, soleil | ≈ 40 Ko |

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

Réglages dans le menu principal : **Sound** (bips et vibreur, à couper pendant une prise son),
**Theme** (Dark = texte allumé sur écran éteint, Light = l'inverse), **Big screen** (le grand
écran, voir plus bas) et **Home zone** (la ville où se trouve le Flipper, voir plus bas). Les réglages sont mémorisés sur la carte SD et
**partagés par les trois apps** : la ville choisie dans l'une vaut pour les autres.

Le rétroéclairage reste allumé tant que l'app est ouverte.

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

## Horloge binaire et fuseaux horaires

L'horloge du Flipper donne l'heure locale, sans notion de fuseau. Règle donc **Home zone**
dans le menu principal sur la ville dont ton Flipper affiche l'heure (Brussels par défaut) :
l'heure des autres villes s'en déduit, heure d'été et heure d'hiver comprises.

- **Vue une ville** : heures, minutes et secondes en binaire, avec le nom de la ville, son
  décalage UTC du moment et `+1d` / `-1d` quand elle est déjà au lendemain ou encore à la veille.
- **Vue monde** : quatre villes à la fois, heures (5 bits) et minutes (6 bits). Un `+` ou un `-`
  après le code de la ville signale le lendemain ou la veille.

Villes : Los Angeles, New York, São Paulo, UTC, London, Brussels, Dubai, Delhi, Bangkok,
Hong Kong, Tokyo, Sydney. Pour en ajouter une, ajoute une ligne au tableau `zones` de
`zones.c` (avec ses coordonnées, utilisées par l'écran du soleil) et augmente `ZONE_COUNT`
dans `app.h`.

Les règles de changement d'heure (Europe, États-Unis, Australie) sont codées en dur : si un
pays les modifie un jour, il faudra mettre `zones.c` à jour.

## Écrans de veille démoscène

- **Bouncing logo** : le logo FLIPPYWOOD rebondit et change de style à chaque bord. Quand il
  touche pile un coin, l'écran fête ça (« CORNER! », bip, LED verte) et compte les coins.
- **Game of life** : l'automate de Conway sur un tore de 64 × 32 cellules. Il repart tout seul
  quand la population s'éteint ou se fige.
- **Fire**, **Tunnel**, **Plasma** : effets calculés pixel par pixel, tramés en 1 bit pour
  simuler des niveaux de gris.
- **Lissajous** : figures d'oscilloscope sur graticule, qui tournent et changent toutes les
  15 secondes.

## Horloges et outils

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

## Shortwave radio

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

### Horaires des stations

Les grilles viennent des relevés d'octobre 2026 publiés dans la lettre *Numbers & Oddities*
n° 349 (d'après Priyom et les écouteurs). Les jours et les heures sont assez stables, mais
les stations russes changent de fréquence chaque mois ou presque : la fréquence affichée
est la dernière relevée. Un créneau russe comprend souvent trois émissions identiques à
20 minutes d'intervalle, chacune sur sa propre fréquence ; le récepteur change de fréquence
tout seul entre deux émissions.

Pour mettre une grille à jour, modifie les tableaux `sched_…` en haut de `radio.c` : chaque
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

## Space

Tout est calculé sur le Flipper, sans internet, à partir de l'horloge et de la **Home zone**.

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

### Écrans de veille spatiaux

- **Earth globe** (dans FW Space & Clock) : la Terre tourne, éclairée comme en ce moment, avec
  la position réelle de l'ISS et son orbite.
- **Rocket launch** : compte à rebours, allumage, décollage, max-Q, largage des boosters et
  du premier étage, mise en orbite, avec la télémétrie (temps de vol accéléré).
- **Hyperspace** : croisière, chargement de l'hyperpropulseur, saut, tunnel, puis sortie près
  d'une planète.
- **Starship** : un vaisseau 3D à facettes ombrées, à faire tourner avec les flèches.
- **Docking** : approche d'une station jusqu'à l'amarrage, vue de la caméra d'alignement, avec
  distance, vitesse et écarts.

Les vaisseaux, la fusée et la station sont des dessins originaux.

## FW Docking (jeu)

`flippywood_docking.fap`, rangé dans `Apps > Games`. Amarre ta capsule au port d'une station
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

## FW Marine (côte belge, Escaut, ports voisins)

`flippywood_marine.fap`. Tout est calculé sur le Flipper, sans internet.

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
  défiler), ou port. Les valeurs sont mémorisées sur la carte SD.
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

## Texte du terminal personnalisé

Pour coller au scénario d'un film, crée le fichier
`SD Card/apps_data/flippywood/terminal.txt` : une ligne de texte par ligne,
21 caractères maximum, 32 lignes maximum, sans accents. Le terminal les tape dans l'ordre,
en boucle. Voir `terminal_example.txt`.

## Installation

Copie les `.fap` voulus (`flippywood.fap`, `flippywood_savers.fap`, `flippywood_space.fap`)
dans `SD Card/apps/Tools/` (application mobile Flipper en Bluetooth, qFlipper, ou lecteur de
carte SD), puis lance-les depuis `Apps > Tools` : **Flippywood**, **FW Screensavers** et
**FW Space & Clock**.

Le `.fap` doit être compilé pour la version du firmware installée sur le Flipper. Si le
Flipper affiche une erreur de version d'API au lancement, mets le firmware à jour ou recompile.

## Compilation

Avec [ufbt](https://pypi.org/project/ufbt/), pour le firmware Momentum :

```sh
pip install ufbt
ufbt update --index-url=https://up.momentum-fw.dev/firmware/directory.json
ufbt            # les trois .fap arrivent dans dist/
ufbt launch APPID=flippywood_space   # compile, envoie et lance une des apps (Flipper en USB)
```

Pour le firmware officiel, lance simplement `ufbt update` à la place de la deuxième ligne.

Sans rien installer : le workflow `.github/workflows/build.yml` compile les `.fap` à chaque
push sur GitHub. Ils se téléchargent dans l'onglet **Actions** du dépôt, section *Artifacts*.

## Mises à jour automatiques

Le Flipper n'a pas d'accès à internet : l'automatisation se fait sur GitHub, et il reste à
copier les fichiers sur la carte SD.

- `.github/workflows/update-data.yml` tourne chaque lundi (et à la demande, onglet
  **Actions** > *Weekly data update* > *Run workflow*). Il télécharge les éléments orbitaux à
  jour sur CelesTrak (`tools/update_tle.py`), les enregistre dans le dépôt (`data/tle.txt`
  et `tle_builtin.inc`), recompile les apps et publie une *release*.
- Liens stables vers la dernière version, à garder en favori sur le téléphone :
  `…/releases/latest/download/tle.txt` et `…/releases/latest/download/flippywood_space.fap`.
- `tle.txt` va dans `SD Card/apps_data/flippywood/` ; les `.fap` dans `SD Card/apps/`.

Les marées, les planètes, Mars et Voyager n'ont pas besoin de mise à jour. Les grilles radio
(`sched_…` dans `radio.c`) se mettent à jour à la main, par une modification du dépôt ; la
compilation et la publication suivent automatiquement.

## Organisation du code

| Fichier | Rôle |
| --- | --- |
| `application.fam` | Les trois apps et la liste des fichiers de chacune |
| `app_flippywood.c`, `app_savers.c`, `app_space.c` | Menus, modules et point d'entrée de chaque app |
| `main.c` | Glue Flipper : écran, timer, son, LED, vibreur, carte SD |
| `core.c` | Moteur de menu et aiguillage des modes, commun aux trois apps |
| `gfx.c` | Thème, gros texte, sprites, mini terminal |
| `props.c` | Accessoires de film |
| `boot.c` | Simulateur de boot (moteur de script + bureau) |
| `savers.c` | Écrans de veille (étoiles, pluie de code, tuyaux, labyrinthe, disquettes) |
| `demo.c` | Écrans de veille démoscène (logo, vie, feu, tunnel, plasma, Lissajous) |
| `clocks.c` | Horloges et outils |
| `radio.c` | Stations ondes courtes : données, grilles horaires, sons simulés, récepteur, décodeur, fiches |
| `sat.c` | Calculs orbitaux : TLE, SGP4, repères, Soleil, recherche des passages |
| `space.c` | Traceur de satellites (carte, données, passages, ciel, globe) |
| `astro.c` | Planètes, heure de Mars, Voyager |
| `ships.c` | Écrans de veille spatiaux |
| `worldmap.c` | Masques terre / mer de la carte et du globe |
| `zones.c` | Fuseaux horaires, calendrier, coordonnées des villes |
| `deck.c`, `deck.h`, `deck_proto.h` | Grand écran : envoi de l'écran au boîtier Flippywood Deck, touches du boîtier |
| `deck/` | Le boîtier : firmware ESP32 (`firmware/`), pièces 3D (`case/`), documentation |

Ajouter une machine au simulateur de boot revient à écrire un tableau `BootStep` dans
`boot.c` et une ligne de menu dans `app_flippywood.c`.

Les fonctions du firmware marquées `-` dans `api_symbols.csv` (comme `atof` ou `abs`) ne
sont pas disponibles pour une app : les utiliser donne l'erreur « Missing Imports » au
lancement, même si la compilation réussit.

## Note

Si le Flipper affiche « Not enough RAM » au lancement, redémarre-le puis relance l'app : la
mémoire libre se fragmente à l'usage.

Si le « Dark Mode » global de Momentum est activé, les couleurs sont inversées par le
firmware : règle alors **Theme** sur l'autre valeur.
