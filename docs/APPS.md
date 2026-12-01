# Flipverse — fiche des apps pour la charte graphique et la promo

Document de travail pour créer l'identité visuelle et les visuels de promotion.
Il décrit chaque app, ce qu'elle montre à l'écran, à qui elle parle et l'ambiance à donner.
Les captures d'écran sont dans `docs/screens/` ; elles se régénèrent avec
`python3 emulator/screens.py`.

## 1. L'écosystème en une phrase

**Flipverse** est un écosystème de dix-huit apps open source pour Flipper Zero, chacune avec
son domaine, dessinées en 1 bit sur un écran de 128 × 64 pixels : le cinéma, la radio,
l'espace, la mer, le ciel, les écrans de veille, les horloges, l'électronique, l'aviation, la
chimie, la fusée modèle réduit, les satellites radioamateurs et les ballons-sondes, deux jeux
(atterrissage et assistance gravitationnelle) et trois instruments à brancher sur le GPIO
(variomètre, sismographe, compteur Geiger).

Fil conducteur : **de vrais calculs dans un tout petit écran rétro**, sans internet. Chaque
app porte un nom qui dit son domaine, avec un clin d'œil.

| App | Domaine | Fichier | En bref |
| --- | --- | --- | --- |
| Flippywood | Cinéma | `flippywood.fap` | Faux écrans de film, démarrages rétro, outils de plateau |
| Skywave | Radio | `skywave.fap` | 30 stations ondes courtes mythiques, horaires en direct |
| Space Shuttle | Espace | `space_shuttle.fap` | Traceur ISS, éclipses, lever de lune, planètes, Mars, Voyager, calculs d'orbite, jeu d'amarrage |
| Marlin | Mer | `marlin.fap` | Marées de 82 ports d'Europe et tes propres tables, profondeur, cap à suivre, feux, mouillage |
| Sextant | Ciel | `sextant.fap` | Étoiles de navigation, méridienne, horloge astro, étoiles filantes |
| Afterglow | Écrans de veille | `afterglow.fap` | 15 animations rétro, démoscène et spatiales |
| Chronoflip | Horloges | `chronoflip.fap` | Horloges de geek, chronomètre, Pomodoro, soleil |
| Ohm Sweet Ohm | Électronique | `ohm_sweet_ohm.fap` | Résistances, LED, pont diviseur, NE555, bases |
| Squawk | Aviation | `squawk.fap` | Calculateur de vol (E6B), alphabet OACI, transpondeur, signaux lumineux |
| Mendeleev | Chimie | `mendeleev.fap` | Tableau périodique, masse molaire, constantes, unités |
| Liftoff | Fusée modèle réduit | `liftoff.fap` | Moteurs certifiés, apogée, parachute, distances de sécurité, compte à rebours |
| Touchdown | Jeu d'atterrissage | `touchdown.fap` | Approche finale vue du cockpit, PAPI, vent de travers, note sur 1000 |
| Slingshot | Jeu de réflexion | `slingshot.fap` | 12 niveaux d'assistance gravitationnelle, trois étoiles chacun |
| Thermal | Variomètre | `thermal.fap` | Capteur BMP280 sur le GPIO : bips de montée, graphique, journal de vol |
| Richter | Sismographe | `richter.fap` | Accéléromètre MPU6050 sur le GPIO : tambour, détecteur, intensité |
| Becquerel | Compteur Geiger | `becquerel.fap` | Module Geiger sur le GPIO : CPM, µSv/h, clics, dose |
| Uplink | Satellites radioamateurs | `uplink.fap` | Passages, pointage de l'antenne, fréquences corrigées du Doppler |
| Sonde Hunter | Ballons-sondes | `sonde_hunter.fap` | Réception des radiosondes RS41, cap, point de chute (expérimental) |

Vue d'ensemble : `screens/apps.png`.

## 2. Contraintes visuelles communes

À respecter dans tous les visuels, parce que c'est ce qui rend le produit reconnaissable.

- **Écran** : 128 × 64 pixels, 2 couleurs seulement (allumé / éteint). Pas de gris : les
  nuances sont faites en trame de points.
- **Couleurs réelles de l'écran** : pixels orange sur fond noir (thème Dark, par défaut) ou
  noir sur orange (thème Light). Les captures de `docs/screens/` utilisent un orange
  d'aperçu (`#FF8C28` sur `#140A00`) : à recaler sur une photo du vrai écran.
- **Typographie à l'écran** : petites polices bitmap du Flipper, titres en capitales dans un
  bandeau plein en haut de l'écran.
- **Format des captures** : toujours agrandir par un facteur entier (×3, ×4, ×8), sans
  lissage, pour garder des pixels nets.
- **À ne pas utiliser** : le dauphin, le logo et le nom « Flipper » comme élément de marque
  (ils appartiennent à Flipper Devices), ni les logos ou vaisseaux de marques existantes
  (SpaceX, NASA, films). On peut écrire « pour Flipper Zero ». Pour Space Shuttle : une navette
  dessinée pour l'occasion, jamais le logo ni les photos de la NASA.

Pistes pour la charte :

- **Palette** : orange écran, noir chaud, un blanc cassé pour les fonds clairs. Une couleur
  d'accent par app (voir chaque fiche) pour les distinguer sur une grille.
- **Motifs** : grille de pixels, trames de points, bandeaux pleins, coins carrés.
- **Ton** : geek, rétro, précis, un peu pince-sans-rire. Pas de jargon inutile.
- **Format d'icône** : chaque app a une icône 10 × 10 pixels (`icons/icon_<appid>.png`) :
  elles peuvent servir de base à des pictogrammes agrandis.

## 3. Flippywood (cinéma)

- **Promesse** : ton Flipper sur le plateau, devant la caméra et derrière.
- **Le nom** : Hollywood, version Flipper. C'est l'app d'origine du projet.
- **Pour qui** : vidéastes, équipes de tournage, créateurs de contenu, photographes, amateurs
  de rétro informatique.
- **Contenu**
  - *Movie props* : terminal de piratage qui tape tout seul, ACCESS GRANTED, ACCESS DENIED,
    compte à rebours, barre de téléchargement. Texte du terminal personnalisable.
  - *Boot simulator* : BIOS de PC, invite DOS, BASIC 8 bits, console Unix, bureau de 1990.
  - *On set* : clap numérique avec timecode, timelapse, filtre ND et pose longue, profondeur
    de champ, golden hour.
- **Écrans les plus photogéniques** : ACCESS GRANTED, le terminal de piratage, la séquence
  de BIOS, le clap avec son timecode en gros chiffres.
- **Ambiance** : film d'espionnage, plateau de tournage, VHS.
- **Mots-clés** : faux écran, plan serré, clap, rétro.
- **Accent suggéré** : rouge tapis rouge.
- **Captures** : `screens/flippywood.png`.

## 4. Skywave (radio)

- **Promesse** : les signaux les plus mystérieux des ondes courtes, avec leurs horaires.
- **Le nom** : l'onde de ciel, celle qui rebondit sur l'ionosphère et fait le tour du monde.
- **Pour qui** : radioamateurs, écouteurs d'ondes courtes, curieux de guerre froide.
- **Contenu** : encyclopédie de 30 stations (UVB-76, stations de nombres, signaux horaires,
  balises, légendes de la guerre froide) avec un récepteur façon radioamateur, un décodeur
  simulé, les horaires à l'heure locale et une fiche par station. DCF77, WWV, CHU et les
  balises NCDXF en temps réel.
- **Écrans les plus photogéniques** : le récepteur avec sa fréquence en gros chiffres et son
  waterfall, la grille horaire d'une station de nombres.
- **Ambiance** : guerre froide, poste à galène, espionnage, nuits d'écoute.
- **Mots-clés** : ondes courtes, stations de nombres, UVB-76, ionosphère.
- **Accent suggéré** : vert phosphore.
- **Captures** : `screens/skywave.png`.

## 5. Space Shuttle (espace)

- **Promesse** : savoir où est l'ISS et quand la voir passer, sans réseau, et apprendre à
  s'amarrer.
- **Le nom** : la navette, l'image même du voyage spatial.
- **Pour qui** : curieux d'espace, astronomes amateurs, radioamateurs, enseignants, joueurs.
- **Contenu**
  - *ISS tracker* : carte du monde avec la trace de l'orbite et la limite jour / nuit,
    données en direct, prochains passages au-dessus de ta ville (visibles à l'œil nu
    signalés), carte du ciel, globe. Aussi Tiangong et Hubble.
  - *Planets* : système solaire vu de dessus, planètes visibles ce soir.
  - *Mars clock* : heure martienne et jour de mission des rovers.
  - *Voyager* : distance qui défile au kilomètre près.
  - *Moon phase*, *Earth globe*.
  - *Moon tracker* : lever, coucher et hauteur de la Lune sur une courbe, distance,
    périgée, apogée, super lune.
  - *Eclipses* : les 16 prochaines éclipses de Soleil et de Lune, ce qu'on en voit de chez
    soi (part du Soleil cachée), fiche dessinée de chacune.
  - *Orbit lab* : période et vitesse d'une orbite, transfert de Hohmann, équation de la
    fusée, pour la Terre, la Lune et Mars.
  - *Docking game* : amarrer une capsule à une station, six axes, physique newtonienne,
    trois niveaux.
- **Argument fort** : position de l'ISS à quelques mètres du calcul de référence, heures de
  passage à la seconde ; éclipses calculées sur le Flipper, conformes au catalogue de la NASA.
- **Écrans les plus photogéniques** : la carte du monde avec l'orbite, le globe, le compteur
  Voyager, le port d'amarrage avec la croix d'alignement, le Soleil mangé par la Lune.
- **Ambiance** : salle de contrôle, mission spatiale, instruments de bord.
- **Mots-clés** : orbite, passage visible, calcul embarqué, six axes.
- **Accent suggéré** : bleu nuit.
- **Captures** : `screens/space_shuttle.png`.

## 6. Marlin (mer)

- **Promesse** : les marées de 82 ports dans la poche, de la côte belge à la Méditerranée et
  au Royaume-Uni, sans réseau.
- **Le nom** : le marlin, poisson du large, rapide et précis.
- **Pour qui** : plaisanciers, pêcheurs, kayakistes, kitesurfeurs, promeneurs d'estran.
- **Contenu**
  - *Tide table* et *Tide curve* : pleines et basses mers, hauteur à une heure donnée, à
    l'heure locale du port. Côte belge et Escaut : Nieuwpoort, Oostende, Blankenberge,
    Zeebrugge, Vlissingen, Prosperpolder, Antwerpen ; heure de pleine mer seulement pour
    Terneuzen et Hansweert. Et 73 grands ports de Dunkerque à Trieste et de Newlyn à
    Cuxhaven : Manche, Atlantique, Méditerranée, Royaume-Uni, mer du Nord.
  - *Tide port* : le choix du port, région par région (16 régions).
  - *My tables* : tes propres tables de marée officielles, en CSV sur la carte SD ; sur
    ordinateur, `tools/tides.py` convertit les tables CSV ou Excel et exporte les prédictions
    de Marlin.
  - *Depth & draft* : hauteur d'eau et créneaux de passage selon le tirant d'eau.
  - *Springs & neaps* : vives-eaux et mortes-eaux sur 16 jours.
  - *Course & distance* : cap vrai et magnétique, distance, durée entre ports.
  - *Navigation* : cap à suivre avec le courant, vitesse-temps-distance, portée des feux,
    mouillage, Beaufort.
  - Phase de lune, lever et coucher du soleil.
- **Argument fort** : écart moyen d'environ 4 minutes et 5 cm avec les tables officielles
  sur les ports belges ; écart médian de 2 à 10 minutes avec les prédictions officielles
  britanniques (UK Hydrographic Office) sur 17 ports.
- **Mention obligatoire dans toute promo** : prédictions indicatives, ne remplacent ni les
  tables officielles ni les cartes marines. Ne jamais présenter l'app comme un instrument
  de navigation.
- **Écrans les plus photogéniques** : la courbe de marée avec son curseur (la longue pleine
  mer du Havre), la liste des régions de Tide port, le graphique des vives-eaux, l'écran de
  profondeur avec son verdict.
- **Ambiance** : de la mer du Nord à la Méditerranée, cartes marines, instruments de
  passerelle.
- **Mots-clés** : marée, tirant d'eau, 82 ports, hors ligne.
- **Accent suggéré** : bleu-vert mer du Nord.
- **Captures** : `screens/marlin.png`.

## 7. Sextant (ciel et navigation astronomique)

- **Promesse** : lire le ciel comme un navigateur : trouver une étoile, faire le point à
  midi au sextant, ne rater aucune pluie d'étoiles filantes.
- **Le nom** : l'instrument qui mesure la hauteur du Soleil et des étoiles, pont entre
  l'espace et la mer.
- **Pour qui** : plaisanciers et élèves de navigation astronomique, astronomes amateurs,
  photographes de nuit.
- **Contenu**
  - *Star finder* : les 57 étoiles de navigation et Polaris, hauteur et direction
    maintenant, en liste ou sur une carte du ciel.
  - *Noon sight* : latitude par la méridienne du Soleil, avec les corrections du sextant.
  - *Astro clock* : jour julien, temps sidéral, équation du temps, temps GPS.
  - *Meteor showers* : les 13 grands essaims, radiant et Lune au pic.
- **Argument fort** : calculs vérifiés contre PyEphem, une bibliothèque d'astronomie de
  référence : positions d'étoiles à 2 minutes d'arc près.
- **Écrans les plus photogéniques** : la carte du ciel avec l'étoile entourée, la latitude
  en degrés et minutes, l'horloge astro.
- **Ambiance** : quart de nuit, carte du ciel, instruments en laiton, almanach.
- **Mots-clés** : sextant, méridienne, étoiles de navigation, Polaris.
- **Accent suggéré** : bleu marine profond.
- **Captures** : `screens/sextant.png`.

## 8. Afterglow (écrans de veille)

- **Promesse** : quinze animations à laisser tourner, du champ d'étoiles au saut en
  hyperespace.
- **Le nom** : la lueur qui reste sur un vieil écran à tube quand l'image s'éteint.
- **Pour qui** : ceux qui posent leur Flipper sur le bureau, décors de tournage, fans de
  démoscène.
- **Contenu**
  - *Retro* : champ d'étoiles, pluie de code, tuyaux, labyrinthe 3D, disquettes volantes.
  - *Demoscene* : logo FLIPVERSE qui rebondit, jeu de la vie, feu, tunnel, plasma,
    Lissajous.
  - *Space* : lancement de fusée avec télémétrie, saut en hyperespace, vaisseau 3D à
    facettes, amarrage à une station.
- **Écrans les plus photogéniques** : le lancement de fusée, le tunnel d'hyperespace, le
  plasma, le labyrinthe.
- **Ambiance** : économiseurs d'écran des années 90, démos sur disquette, science-fiction.
- **Mots-clés** : hypnotique, nostalgie, pixels, boucle infinie.
- **Accent suggéré** : magenta.
- **Captures** : `screens/afterglow.png`.

## 9. Chronoflip (horloges)

- **Promesse** : l'heure, version geek.
- **Le nom** : l'horloge à palettes qui bascule chaque minute.
- **Pour qui** : bureaux de geeks, étudiants (Pomodoro), photographes (golden hour).
- **Contenu** : horloge binaire multi-fuseaux, Nixie, à palettes, analogique, chronomètre,
  Pomodoro, calendrier avec semaines ISO, phase de lune, soleil et golden hour.
- **Écrans les plus photogéniques** : les tubes Nixie, l'horloge à palettes, l'horloge
  binaire.
- **Ambiance** : bureau d'ingénieur, objets vintage, lumière chaude.
- **Mots-clés** : binaire, Nixie, palettes, Pomodoro.
- **Accent suggéré** : ambre.
- **Captures** : `screens/chronoflip.png`.

## 10. Ohm Sweet Ohm (électronique)

- **Promesse** : les calculs de l'établi, dans la poche.
- **Le nom** : « Home sweet home », avec l'ohm de la loi d'Ohm.
- **Pour qui** : bricoleurs d'électronique, makers, étudiants, utilisateurs du GPIO du
  Flipper.
- **Contenu** : code couleur des résistances à 4 ou 5 bagues, résistance de LED, pont
  diviseur avec la meilleure paire E24, NE555 en astable (qu'on peut écouter), bases
  numériques.
- **Écrans les plus photogéniques** : la résistance dessinée avec ses bagues, le schéma du
  pont diviseur, le signal du 555.
- **Ambiance** : établi, plaque d'essai, fer à souder, schémas.
- **Mots-clés** : ohm, résistance, LED, 555, maker.
- **Accent suggéré** : vert circuit imprimé.
- **Captures** : `screens/ohm_sweet_ohm.png`.

## 11. Squawk (aviation)

- **Promesse** : le calculateur de vol du pilote et l'aide-mémoire radio, dans la poche.
- **Le nom** : « squawk », c'est le code du transpondeur que le contrôleur demande d'afficher
  (« squawk 7000 »).
- **Pour qui** : élèves pilotes, pilotes privés, pilotes ULM et planeur, passionnés
  d'aviation, simulateurs de vol.
- **Contenu**
  - *Wind triangle* : cap à tenir, dérive, vitesse sol et durée de la branche, avec le
    triangle des vitesses dessiné.
  - *Crosswind* : vent de face et de travers sur une piste, rafales comprises.
  - *Airspeed & density alt* : altitude-pression, altitude-densité, vitesse vraie et Mach.
  - *Fuel* : autonomie, réserve, distance franchissable.
  - *Standard atmosphere* : l'atmosphère standard OACI jusqu'au FL650.
  - *Reference* : alphabet OACI avec le morse joué au buzzer et sur la LED, codes
    transpondeur (7500, 7600, 7700…), signaux lumineux de la tour rejoués par la LED.
- **Argument fort** : formules vérifiées contre la table de l'atmosphère standard de l'OACI
  (Doc 7488) et une version indépendante des calculs.
- **Mention obligatoire dans toute promo** : une aide à la formation et à la préparation, pas
  un instrument certifié. Ne jamais la présenter comme un instrument de bord.
- **Écrans les plus photogéniques** : le triangle des vitesses dessiné, le transpondeur sur
  7700, l'altitude-densité d'une journée chaude.
- **Ambiance** : aéroclub, carte VAC, planchette de genou, tour de contrôle.
- **Mots-clés** : E6B, triangle des vitesses, transpondeur, alphabet OACI.
- **Accent suggéré** : bleu ciel.
- **Captures** : `screens/squawk.png`.

## 12. Mendeleev (chimie)

- **Promesse** : le tableau périodique entier sur un écran de 128 × 64.
- **Le nom** : Dmitri Mendeleïev, qui a rangé les éléments en tableau en 1869.
- **Pour qui** : lycéens, étudiants, profs de physique-chimie, laborantins, curieux de
  science.
- **Contenu**
  - *Periodic table* : les 118 éléments, un motif par famille, et une fiche par élément
    (masse molaire, état, électronégativité, fusion, ébullition, densité, découverte,
    configuration électronique).
  - *Molar mass* : masse molaire d'une formule ou de 17 formules toutes faites (eau, glucose,
    caféine…), composition en masse, grammes en moles.
  - *Constants* : 25 constantes physiques, valeurs CODATA 2022.
  - *Unit converter* : longueur, masse, température, pression, énergie, vitesse, volume,
    puissance.
- **Argument fort** : 118 éléments lisibles sur un écran de 8 192 pixels ; masses atomiques de
  l'IUPAC, masses molaires vérifiées contre les valeurs publiées.
- **Écrans les plus photogéniques** : le tableau périodique en motifs, la fiche d'un élément,
  la masse molaire de la caféine.
- **Ambiance** : salle de TP, blouse blanche, verrerie, tableau accroché au mur.
- **Mots-clés** : tableau périodique, masse molaire, CODATA, éléments.
- **Accent suggéré** : violet permanganate.
- **Captures** : `screens/mendeleev.png`.

## 13. Liftoff (fusée modèle réduit)

- **Promesse** : la trousse de terrain du fuséiste : jusqu'où ira la fusée, et quand le
  parachute doit sortir.
- **Le nom** : « liftoff », le décollage annoncé à la fin du compte à rebours.
- **Pour qui** : clubs de fusées modèles réduits, enseignants et élèves, makers.
- **Contenu**
  - *Motors* : 13 moteurs certifiés Estes et AeroTech, de A3 à G80, avec leur courbe de
    poussée.
  - *Apogee & delay* : vol simulé jusqu'à l'apogée et retard d'éjection conseillé, courbe
    d'altitude.
  - *Parachute* : diamètre pour une vitesse de descente, dérive au vent.
  - *Range safety* : taille du terrain et distance des spectateurs (code de sécurité de la
    NAR).
  - *Countdown* : compte à rebours avec la LED et le buzzer.
- **Argument fort** : données de certification de thrustcurve.org ; simulateur vérifié contre
  une intégration indépendante.
- **Mention obligatoire dans toute promo** : Liftoff n'allume jamais rien. La mise à feu reste
  sur le boîtier de lancement, avec sa clé de sécurité ; respecter le code de sécurité et les
  règles locales. Ne jamais montrer le Flipper comme un boîtier de mise à feu.
- **Écrans les plus photogéniques** : la courbe de poussée d'un moteur, la courbe d'altitude,
  le compte à rebours qui finit sur LIFTOFF.
- **Ambiance** : terrain de lancement, rampe, fumée blanche, parachute qui s'ouvre.
- **Mots-clés** : fusée, apogée, retard d'éjection, moteur certifié.
- **Accent suggéré** : rose fluo, comme un parachute de fusée.
- **Captures** : `screens/liftoff.png`.

## 14. Touchdown (jeu d'atterrissage)

- **Promesse** : un atterrissage parfait, noté sur 1000.
- **Le nom** : « touchdown », l'instant où les roues touchent la piste.
- **Pour qui** : joueurs, passionnés d'aviation, élèves pilotes qui veulent sentir l'arrondi.
- **Contenu** : approche finale d'un avion léger vue du cockpit, piste en perspective,
  horizon qui s'incline, PAPI à l'écran et sur la LED, arrondi au palonnier sous 30 ft,
  quatre niveaux (Calm day, Crosswind, Gusty, Short field), note sur la vitesse verticale, le
  point de toucher, l'axe et l'alignement, meilleurs scores gardés.
- **Écrans les plus photogéniques** : la piste en perspective avec les quatre feux du PAPI,
  l'horizon incliné par le vent de travers, la note après un kiss landing.
- **Ambiance** : cockpit d'avion léger, fin d'après-midi, piste qui grandit dans le
  pare-brise.
- **Mots-clés** : atterrissage, PAPI, vent de travers, arrondi.
- **Accent suggéré** : corail.
- **Captures** : `screens/touchdown.png`.

## 15. Slingshot (jeu de réflexion)

- **Promesse** : la mécanique céleste comme un jeu de billard.
- **Le nom** : la fronde, le surnom de l'assistance gravitationnelle (« gravitational
  slingshot »).
- **Pour qui** : joueurs de puzzle, curieux d'espace, profs de physique.
- **Contenu** : 12 niveaux (de *First light* à *Deep space*), planètes fixes ou en orbite,
  visée en pointillés, poussées en vol, trois étoiles par niveau ; la gravité suit vraiment
  l'inverse du carré de la distance.
- **Argument fort** : chaque niveau a été résolu par un ordinateur qui a essayé tous les tirs :
  le par est le meilleur tir possible.
- **Écrans les plus photogéniques** : la trajectoire qui frôle une planète, la grille des
  niveaux avec ses étoiles.
- **Ambiance** : jeu d'arcade, trajectoires de sondes, Voyager qui passe Jupiter.
- **Mots-clés** : assistance gravitationnelle, orbite, puzzle, trois étoiles.
- **Accent suggéré** : cyan.
- **Captures** : `screens/slingshot.png`.

## 16. Thermal (variomètre)

- **Promesse** : un variomètre qui bipe dans les thermiques, pour 3 euros de capteur.
- **Le nom** : la thermique, la colonne d'air chaud qui fait monter parapentes et planeurs.
- **Pour qui** : parapentistes, libéristes, vélivoles, makers.
- **Contenu**
  - *Vario* : vitesse verticale en gros chiffres, altitude, moyenne de la thermique, bips de
    montée et son de descente.
  - *Graph* : les deux dernières minutes, altitude et montée.
  - *Flight log* : le vol enregistré en CSV sur la carte SD, une ligne par seconde.
  - *Setup* : QNH ou altitude du décollage, seuils des sons, mètres ou pieds.
  - *Wiring* : quatre fils, et ce que le Flipper trouve sur le bus.
- **Argument fort** : capteur BMP280 à environ 3 euros, quatre fils, filtre de Kalman qui suit
  une thermique en moins d'une seconde.
- **Mention obligatoire dans toute promo** : un instrument de loisir, qui ne remplace ni le
  variomètre ni l'altimètre certifiés.
- **Écrans les plus photogéniques** : la vitesse verticale en gros chiffres, le graphique en
  escalier d'une thermique enroulée, le schéma de branchement.
- **Ambiance** : décollage en montagne, cumulus, voile colorée, sellette.
- **Mots-clés** : vario, thermique, BMP280, parapente.
- **Accent suggéré** : vert anis.
- **Captures** : `screens/thermal.png`.

## 17. Richter (sismographe)

- **Promesse** : sentir le sol bouger, avec un capteur de 3 euros.
- **Le nom** : Charles Richter, et son échelle que tout le monde connaît.
- **Pour qui** : curieux de géologie, profs de sciences, makers, habitants des zones
  sismiques.
- **Contenu**
  - *Drum* : le tracé qui défile comme sur le tambour d'un sismographe.
  - *Detector* : détecteur STA/LTA des stations sismiques, avec alarme.
  - *Events* : les séismes détectés, accélération maximale et intensité de Mercalli,
    enregistrés sur la carte SD.
  - *Level* : un niveau à bulle.
  - *Wiring* : quatre fils.
- **Argument fort** : le détecteur des vraies stations sismiques ; l'app explique pourquoi un
  seul capteur donne l'intensité et pas la magnitude.
- **Mention obligatoire dans toute promo** : l'app mesure l'intensité ressentie là où est le
  capteur, pas la magnitude de Richter ; les pas et les portes font aussi trembler le sol.
- **Écrans les plus photogéniques** : le tambour avec un séisme qui arrive, la liste des
  séismes en chiffres romains.
- **Ambiance** : observatoire, papier millimétré, aiguille qui tremble.
- **Mots-clés** : sismographe, séisme, MPU6050, Mercalli.
- **Accent suggéré** : ocre.
- **Captures** : `screens/richter.png`.

## 18. Becquerel (compteur Geiger)

- **Promesse** : entendre la radioactivité naturelle, clic par clic.
- **Le nom** : Henri Becquerel, qui a découvert la radioactivité, et l'unité qui porte son nom.
- **Pour qui** : makers, curieux de physique, randonneurs sur les roches granitiques,
  collectionneurs de minéraux.
- **Contenu**
  - *Counter* : coups par minute, débit de dose en µSv/h, incertitude, clics et LED, alarme.
  - *History* : la dernière minute et les deux dernières heures ; une ligne par minute sur la
    carte SD.
  - *Dose* : la dose depuis le début, comparée à une banane, une radio dentaire, un vol
    Paris-New York.
  - *Tube & alarm* : J305, M4011, SBM-20, STS-5 ou valeur personnalisée.
  - *Wiring* : trois fils, alimentés par la sortie 5 V du Flipper.
- **Argument fort** : un module à environ 25 euros, trois fils, le Flipper fait le reste.
- **Mention obligatoire dans toute promo** : un instrument de loisir pour la radioactivité
  naturelle, pas un dosimètre. Ne jamais montrer de source ouverte ni de manipulation
  dangereuse.
- **Écrans les plus photogéniques** : le compteur avec sa barre logarithmique, l'histogramme
  des deux heures, la dose comparée à une banane.
- **Ambiance** : laboratoire des années 50, trèfle jaune et noir, granit, minéraux.
- **Mots-clés** : Geiger, radioactivité, CPM, microsievert.
- **Accent suggéré** : jaune radioactif.
- **Captures** : `screens/becquerel.png`.

## 19. Uplink (satellites radioamateurs)

- **Promesse** : contacter l'ISS avec un talkie-walkie : quand, où pointer, sur quelle
  fréquence.
- **Le nom** : la liaison montante, de la station au sol vers le satellite.
- **Pour qui** : radioamateurs, écouteurs, clubs, curieux d'espace.
- **Contenu**
  - *Satellites* : ISS, SO-50, AO-91, PO-101, RS-44, AO-07, FO-29, et le prochain passage de
    chacun.
  - *Live* : où pointer l'antenne (azimut, élévation) et les fréquences corrigées de l'effet
    Doppler, arrondies aux canaux de 5 kHz, avec un bip pour changer de canal.
  - *Passes* : les passages des trois prochains jours et leur trace dans le ciel.
  - *Frequencies* : la table des fréquences, modes et sous-tons.
- **Argument fort** : orbites SGP4 calculées sur le Flipper, vérifiées contre PyEphem :
  vitesse radiale à 5 m/s près, passages à la seconde ; éléments orbitaux mis à jour chaque
  semaine.
- **Mention obligatoire dans toute promo** : émettre demande une licence de radioamateur ; le
  Flipper n'émet pas, il guide la radio.
- **Écrans les plus photogéniques** : la rose des vents avec la flèche de l'antenne et les
  fréquences qui glissent, la trace d'un passage dans le ciel.
- **Ambiance** : antenne Yagi tenue à bout de bras, nuit étoilée, radio bibande, carnet de
  trafic.
- **Mots-clés** : satellite, Doppler, antenne, ISS, AMSAT.
- **Accent suggéré** : argent, comme les panneaux d'un satellite.
- **Captures** : `screens/uplink.png`.

## 20. Sonde Hunter (ballons-sondes, expérimental)

- **Promesse** : suivre un ballon-sonde météo jusqu'à l'endroit où il retombe.
- **Le nom** : les « sonde hunters », ces chasseurs qui vont récupérer les radiosondes.
- **Pour qui** : radioamateurs, chasseurs de sondes, passionnés de météo, randonneurs
  curieux.
- **Contenu**
  - *Receiver* : réception de la Vaisala RS41 entre 400 et 406 MHz avec la radio du
    Flipper, balayage de la bande.
  - *Track* : cap, distance, altitude, montée ou descente de la sonde.
  - *Data* : tout ce que dit la dernière trame.
  - *Landing* : vent mesuré tranche par tranche et point de chute prévu.
  - *Setup* : position, altitude d'éclatement, vitesse de chute, bips de chasse.
- **Argument fort** : rien à brancher, la radio intégrée du Flipper suffit ; décodeur RS41
  écrit pour Flipverse.
- **Mention obligatoire dans toute promo** : expérimental, testé dans l'émulateur seulement,
  en attente d'une vraie sonde ; réception seulement, l'app n'émet jamais ; pas d'intrusion
  sur un terrain privé pour récupérer une sonde.
- **Écrans les plus photogéniques** : la flèche vers la sonde avec la distance, le profil de
  vent tranche par tranche, BURST à 30 km.
- **Ambiance** : ballon blanc dans le ciel, champ au petit matin, chasse au trésor, carte
  topographique.
- **Mots-clés** : radiosonde, ballon météo, RS41, chasse.
- **Accent suggéré** : blanc de latex, comme le ballon.
- **Captures** : `screens/sonde_hunter.png`.

## 21. Idées de visuels de promo

- **Grille des dix-huit apps** : dix-huit écrans orange alignés, une couleur d'accent chacun
  (`screens/apps.png` comme point de départ).
- **Avant / après** : le Flipper éteint, puis ACCESS GRANTED en plein écran.
- **Série « un écran, un chiffre »** : « 30 stations », « 6 axes », « 4 minutes d'écart »,
  « 25 milliards de km » (Voyager), « 4,7 kΩ », « 118 éléments », « 7700 », « 30 km »
  (ballon-sonde).
- **Boucles animées courtes** (GIF ou vidéo verticale) : lancement de fusée, saut en
  hyperespace, courbe de marée qui défile, ISS qui traverse la carte, clap, piste qui grandit
  dans le pare-brise de Touchdown, sonde qui frôle une planète dans Slingshot, tambour du
  sismographe.
- **Le Flipper branché** : Thermal, Richter et Becquerel avec leur module et quatre fils,
  photographiés comme des kits d'électronique.
- **Affiche rétro** par app, dans le style des notices d'ordinateurs des années 80.

## 22. Textes courts réutilisables

- Flipverse : « Dix-huit mondes. Un Flipper. »
- Flippywood : « Ton Flipper fait son cinéma. »
- Skywave : « Les ondes courtes ont des secrets. Et des horaires. »
- Space Shuttle : « L'ISS passe ce soir. Ton Flipper sait quand. »
- Marlin : « La marée, hors ligne. »
- Sextant : « Midi pile. Ta latitude. »
- Afterglow : « Quinze façons de ne rien faire, en 1 bit. »
- Chronoflip : « L'heure, en binaire, en Nixie ou en palettes. »
- Ohm Sweet Ohm : « Jaune, violet, rouge, or : 4,7 kΩ. »
- Squawk : « Squawk 7000. Le reste est calculé. »
- Mendeleev : « 118 éléments. 8 192 pixels. »
- Liftoff : « Trois, deux, un… à toi d'appuyer. »
- Touchdown : « Deux blancs, deux rouges. Pose-la. »
- Slingshot : « Frôle la planète. Garde le carburant. »
- Thermal : « Bip, bip, bip : ça monte. »
- Richter : « Le sol bouge. Ton Flipper le sent. »
- Becquerel : « Clic. Clic. Clic. C'est naturel. »
- Uplink : « L'ISS passe. Ta radio est prête. »
- Sonde Hunter : « Elle tombe du ciel. Va la chercher. »

Ce sont des propositions de départ, à réécrire avec ta voix.

## 23. Informations pratiques

- Dépôt : `github.com/dafreshtouch/flipverse`
- Compatibilité : Flipper Zero, firmwares officiel, Unleashed et Momentum (une build par
  firmware, testé dans l'émulateur du dépôt).
- Installation : le pack `flipverse-X.Y.Z-<firmware>-sd-card.zip` de chaque release
  (`official`, `unleashed` ou `momentum`), à décompresser à la racine de la carte SD ; il
  contient les dix-huit apps.
- Matériel : Thermal, Richter et Becquerel demandent un petit module branché sur le GPIO
  (de 3 à 25 euros environ, voir la section *Matériel* du README) ; Sonde Hunter se sert de la
  radio du Flipper ; les autres apps n'ont besoin de rien.
- Licence : MIT (voir `LICENSE` ; auteur dafreshtouch, écrit avec Claude, voir `AUTHORS.md`).
