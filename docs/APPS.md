# Flipverse — fiche des apps pour la charte graphique et la promo

Document de travail pour créer l'identité visuelle et les visuels de promotion.
Il décrit chaque app, ce qu'elle montre à l'écran, à qui elle parle et l'ambiance à donner.
Les captures d'écran sont dans `docs/screens/` ; elles se régénèrent avec
`python3 emulator/screens.py`.

## 1. L'écosystème en une phrase

**Flipverse** est un écosystème de huit apps open source pour Flipper Zero, une par domaine,
dessinées en 1 bit sur un écran de 128 × 64 pixels : le cinéma, la radio, l'espace, la mer,
le ciel, les écrans de veille, les horloges et l'électronique.

Fil conducteur : **de vrais calculs dans un tout petit écran rétro**, sans internet. Chaque
app porte un nom qui dit son domaine, avec un clin d'œil.

| App | Domaine | Fichier | En bref |
| --- | --- | --- | --- |
| Flippywood | Cinéma | `flippywood.fap` | Faux écrans de film, démarrages rétro, outils de plateau |
| Skywave | Radio | `skywave.fap` | 30 stations ondes courtes mythiques, horaires en direct |
| Space Shuttle | Espace | `space_shuttle.fap` | Traceur ISS, éclipses, lever de lune, planètes, Mars, Voyager, calculs d'orbite, jeu d'amarrage |
| Marlin | Mer | `marlin.fap` | Marées belges, profondeur, cap à suivre, feux, mouillage |
| Sextant | Ciel | `sextant.fap` | Étoiles de navigation, méridienne, horloge astro, étoiles filantes |
| Afterglow | Écrans de veille | `afterglow.fap` | 15 animations rétro, démoscène et spatiales |
| Chronoflip | Horloges | `chronoflip.fap` | Horloges de geek, chronomètre, Pomodoro, soleil |
| Ohm Sweet Ohm | Électronique | `ohm_sweet_ohm.fap` | Résistances, LED, pont diviseur, NE555, bases |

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

- **Promesse** : les marées de la côte belge et de l'Escaut dans la poche, sans réseau.
- **Le nom** : le marlin, poisson du large, rapide et précis.
- **Pour qui** : plaisanciers, pêcheurs, kayakistes, kitesurfeurs, promeneurs d'estran.
- **Contenu**
  - *Tide table* et *Tide curve* : pleines et basses mers, hauteur à une heure donnée.
    Nieuwpoort, Oostende, Blankenberge, Zeebrugge, Vlissingen, Prosperpolder, Antwerpen ;
    heure de pleine mer seulement pour Terneuzen, Hansweert et quatre ports français.
  - *Depth & draft* : hauteur d'eau et créneaux de passage selon le tirant d'eau.
  - *Springs & neaps* : vives-eaux et mortes-eaux sur 16 jours.
  - *Course & distance* : cap vrai et magnétique, distance, durée entre ports.
  - *Navigation* : cap à suivre avec le courant, vitesse-temps-distance, portée des feux,
    mouillage, Beaufort.
  - Phase de lune, lever et coucher du soleil.
- **Argument fort** : écart moyen d'environ 4 minutes et 5 cm avec les tables officielles
  sur les ports belges.
- **Mention obligatoire dans toute promo** : prédictions indicatives, ne remplacent ni les
  tables officielles ni les cartes marines. Ne jamais présenter l'app comme un instrument
  de navigation.
- **Écrans les plus photogéniques** : la courbe de marée avec son curseur, le graphique des
  vives-eaux, l'écran de profondeur avec son verdict.
- **Ambiance** : mer du Nord, cartes marines, instruments de passerelle.
- **Mots-clés** : marée, tirant d'eau, côte belge, hors ligne.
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

## 11. Idées de visuels de promo

- **Grille des huit apps** : huit écrans orange alignés, une couleur d'accent chacun
  (`screens/apps.png` comme point de départ).
- **Avant / après** : le Flipper éteint, puis ACCESS GRANTED en plein écran.
- **Série « un écran, un chiffre »** : « 30 stations », « 6 axes », « 4 minutes d'écart »,
  « 25 milliards de km » (Voyager), « 4,7 kΩ ».
- **Boucles animées courtes** (GIF ou vidéo verticale) : lancement de fusée, saut en
  hyperespace, courbe de marée qui défile, ISS qui traverse la carte, clap.
- **Affiche rétro** par app, dans le style des notices d'ordinateurs des années 80.

## 12. Textes courts réutilisables

- Flipverse : « Huit mondes. Un Flipper. »
- Flippywood : « Ton Flipper fait son cinéma. »
- Skywave : « Les ondes courtes ont des secrets. Et des horaires. »
- Space Shuttle : « L'ISS passe ce soir. Ton Flipper sait quand. »
- Marlin : « La marée, hors ligne. »
- Sextant : « Midi pile. Ta latitude. »
- Afterglow : « Quinze façons de ne rien faire, en 1 bit. »
- Chronoflip : « L'heure, en binaire, en Nixie ou en palettes. »
- Ohm Sweet Ohm : « Jaune, violet, rouge, or : 4,7 kΩ. »

Ce sont des propositions de départ, à réécrire avec ta voix.

## 13. Informations pratiques

- Dépôt : `github.com/dafreshtouch/flipverse`
- Compatibilité : Flipper Zero, firmware Momentum (testé dans l'émulateur du dépôt, compilé
  pour Momentum).
- Installation : le pack `flipverse-X.Y.Z-sd-card.zip` de chaque release, à décompresser à
  la racine de la carte SD.
- Licence : MIT (voir `LICENSE` ; auteur dafreshtouch, écrit avec Claude, voir `AUTHORS.md`).
