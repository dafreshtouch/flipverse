# Flippywood — fiche des apps pour la charte graphique et la promo

Document de travail pour créer l'identité visuelle et les visuels de promotion.
Il décrit chaque app, ce qu'elle montre à l'écran, à qui elle parle et l'ambiance à donner.
Les captures d'écran sont dans `docs/screens/`.

## 1. La famille en une phrase

**Flippywood** est une collection de cinq apps open source pour Flipper Zero, dessinées en
1 bit sur un écran de 128 × 64 pixels : des accessoires de tournage, des écrans de veille,
des outils d'astronomie, un jeu d'amarrage spatial et des outils pour les marins.

Fil conducteur : **de vrais calculs dans un tout petit écran rétro**, sans internet.

| App | Nom affiché | Fichier | En bref |
| --- | --- | --- | --- |
| Flippywood | Flippywood | `flippywood.fap` | Faux écrans de film, démarrages rétro, radio ondes courtes |
| Écrans de veille | FW Screensavers | `flippywood_savers.fap` | 15 animations rétro, démoscène et spatiales |
| Espace et horloges | FW Space & Clock | `flippywood_space.fap` | Traceur ISS, planètes, Mars, Voyager, horloges |
| Jeu | FW Docking | `flippywood_docking.fap` | Amarrage à une station spatiale, 6 axes |
| Marine | FW Marine | `flippywood_marine.fap` | Marées belges, profondeur, cap et distance |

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
  (SpaceX, NASA, films). On peut écrire « pour Flipper Zero ».

Pistes pour la charte :

- **Palette** : orange écran, noir chaud, un blanc cassé pour les fonds clairs. Une couleur
  d'accent par app (voir chaque fiche) pour les distinguer sur une grille.
- **Motifs** : grille de pixels, trames de points, bandeaux pleins, coins carrés.
- **Ton** : geek, rétro, précis, un peu pince-sans-rire. Pas de jargon inutile.
- **Format d'icône** : chaque app a une icône 10 × 10 pixels (`icon*.png`) : elles peuvent
  servir de base à des pictogrammes agrandis.

## 3. Flippywood (app principale)

- **Promesse** : transformer le Flipper en accessoire de tournage et en machine à remonter
  le temps.
- **Pour qui** : vidéastes, équipes de tournage, créateurs de contenu, amateurs de rétro
  informatique et de radio.
- **Contenu**
  - *Movie props* : terminal de piratage qui tape tout seul, ACCESS GRANTED, ACCESS DENIED,
    compte à rebours, barre de téléchargement. Texte du terminal personnalisable.
  - *Boot simulator* : BIOS de PC, invite DOS, BASIC 8 bits, console Unix, bureau de 1990.
  - *Shortwave radio* : encyclopédie de 30 stations (UVB-76, stations de nombres, signaux
    horaires…) avec un récepteur façon radioamateur, un décodeur simulé et les horaires
    d'émission.
- **Écrans les plus photogéniques** : ACCESS GRANTED, le terminal de piratage, le récepteur
  radio avec sa fréquence en gros chiffres, la séquence de BIOS.
- **Ambiance** : film d'espionnage, salle des machines, guerre froide, VHS.
- **Mots-clés** : faux écran, plan serré, rétro, ondes courtes, stations de nombres.
- **Accent suggéré** : vert phosphore.
- **Captures** : `screens/menus.png`, `screens/radio.png`, `screens/props.png`.

## 4. FW Screensavers

- **Promesse** : quinze animations à laisser tourner, du champ d'étoiles au saut en
  hyperespace.
- **Pour qui** : ceux qui posent leur Flipper sur le bureau, décors de tournage, fans de
  démoscène.
- **Contenu**
  - *Retro* : champ d'étoiles, pluie de code, tuyaux, labyrinthe 3D, disquettes volantes.
  - *Demoscene* : logo qui rebondit, jeu de la vie, feu, tunnel, plasma, Lissajous.
  - *Space* : lancement de fusée avec télémétrie, saut en hyperespace, vaisseau 3D à
    facettes, amarrage à une station.
- **Écrans les plus photogéniques** : le lancement de fusée (compte à rebours puis montée),
  le tunnel d'hyperespace, le feu, le plasma.
- **Ambiance** : économiseurs d'écran des années 90, démos sur disquette, science-fiction.
- **Mots-clés** : hypnotique, nostalgie, pixels, boucle infinie.
- **Accent suggéré** : magenta.
- **Captures** : `screens/menus.png`, `screens/space.png` (dernière ligne).

## 5. FW Space & Clock

- **Promesse** : savoir où est l'ISS et quand la voir passer, sans réseau.
- **Pour qui** : curieux d'espace, astronomes amateurs, radioamateurs, enseignants.
- **Contenu**
  - *ISS tracker* : carte du monde avec la trace de l'orbite et la limite jour / nuit,
    données en direct, prochains passages au-dessus de ta ville (visibles à l'œil nu
    signalés), carte du ciel, globe. Aussi Tiangong et Hubble.
  - *Planets* : système solaire vu de dessus, planètes visibles ce soir.
  - *Mars clock* : heure martienne et jour de mission des rovers.
  - *Voyager* : distance qui défile au kilomètre près.
  - *Clocks & tools* : horloge binaire multi-fuseaux, Nixie, à palettes, analogique,
    chronomètre, Pomodoro, calendrier, phase de lune, soleil et golden hour.
- **Argument fort** : position de l'ISS à quelques mètres du calcul de référence, heures de
  passage à la seconde.
- **Écrans les plus photogéniques** : la carte du monde avec l'orbite, le globe, le compteur
  Voyager, l'horloge martienne.
- **Ambiance** : salle de contrôle, mission spatiale, instruments de bord.
- **Mots-clés** : orbite, passage visible, calcul embarqué, hors ligne.
- **Accent suggéré** : bleu nuit.
- **Captures** : `screens/space.png`, `screens/menus.png`.

## 6. FW Docking (jeu)

- **Promesse** : amarrer une capsule à une station spatiale, avec de la vraie physique.
- **Pour qui** : joueurs, fans d'espace, amateurs de simulateurs exigeants.
- **Contenu** : six axes à contrôler (trois translations, trois rotations), propulseurs à
  impulsions, rien ne freine tout seul. Trois niveaux : Easy, Normal, Hard (dérive et
  carburant limité). Score selon le temps, le carburant et la précision.
- **Écrans les plus photogéniques** : la station au loin avec ses panneaux solaires, le
  port d'amarrage en gros plan avec la croix d'alignement, le bandeau DOCKED!.
- **Ambiance** : calme, tension, précision. Lent et hypnotique plutôt qu'arcade.
- **Mots-clés** : six axes, newtonien, patience, contact.
- **Accent suggéré** : blanc froid ou cyan.
- **Captures** : `screens/docking.png`.

## 7. FW Marine

- **Promesse** : les marées de la côte belge et de l'Escaut dans la poche, sans réseau.
- **Pour qui** : plaisanciers, pêcheurs, kayakistes, kitesurfeurs, promeneurs d'estran.
- **Contenu**
  - *Tide table* et *Tide curve* : pleines et basses mers, hauteur à une heure donnée.
    Nieuwpoort, Oostende, Blankenberge, Zeebrugge, Vlissingen, Prosperpolder, Antwerpen ;
    heure de pleine mer seulement pour Terneuzen, Hansweert et quatre ports français.
  - *Depth & draft* : hauteur d'eau et créneaux de passage selon le tirant d'eau.
  - *Springs & neaps* : vives-eaux et mortes-eaux sur 16 jours.
  - *Course & distance* : cap vrai et magnétique, distance, durée entre ports.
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
- **Captures** : `screens/marine.png`.

## 8. Idées de visuels de promo

- **Grille des cinq apps** : cinq écrans orange alignés, une couleur d'accent chacun.
- **Avant / après** : le Flipper éteint, puis ACCESS GRANTED en plein écran.
- **Série « un écran, un chiffre »** : « 30 stations », « 6 axes », « 4 minutes d'écart »,
  « 25 milliards de km » (Voyager).
- **Boucles animées courtes** (GIF ou vidéo verticale) : lancement de fusée, saut en
  hyperespace, courbe de marée qui défile, ISS qui traverse la carte.
- **Affiche rétro** par app, dans le style des notices d'ordinateurs des années 80.

## 9. Textes courts réutilisables

- Flippywood : « Ton Flipper fait son cinéma. »
- FW Screensavers : « Quinze façons de ne rien faire, en 1 bit. »
- FW Space & Clock : « L'ISS passe ce soir. Ton Flipper sait quand. »
- FW Docking : « Six axes. Zéro frein. »
- FW Marine : « La marée, hors ligne. »

Ce sont des propositions de départ, à réécrire avec ta voix.

## 10. Informations pratiques

- Dépôt : `github.com/dafreshtouch/flippywood`
- Compatibilité : Flipper Zero, firmware Momentum (testé en simulateur, compilé pour
  Momentum).
- Licence : MIT (voir `LICENSE` ; auteur dafreshtouch, écrit avec Claude, voir `AUTHORS.md`).
