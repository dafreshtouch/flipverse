# Flipverse Deck : le grand écran

Un boîtier imprimé en 3D avec un écran couleur de 3,5" et une ESP32-S3, relié au Flipper
par son port GPIO. Toutes les apps Flipverse (de Flippywood à Sonde Hunter) y envoient leur
écran, affiché trois fois plus grand
en vert phosphore (ou ambre, orange Flipper, bleu glacier...), et les boutons du boîtier
pilotent l'app comme ceux du Flipper.

Le boîtier ne sert qu'aux apps Flipverse : il ne montre rien des autres apps ni des menus
du Flipper. Sans app Flipverse lancée, il affiche un écran d'attente.

**Sans boîtier** : l'[émulateur](../emulator/README.fr.md#matériel-simulé) a un Deck simulé
sur son USART. Active **Big screen** dans une app : le menu passe à ON, et le panneau
Capteurs donne les boutons du boîtier et dit s'il montre exactement l'écran du Flipper.

![Le boîtier, vu de face](img/deck_front.png)

![Vue éclatée](img/deck_exploded.png)

Trois réglages de couleur et de style, simulés à partir de captures de Space Shuttle :

![Palettes et styles](img/screen_styles.png)

> Rien de tout ça n'a encore été monté pour de vrai : le code compile (app Flipper et
> firmware ESP32), les pièces ont été vérifiées en CAO (aucune collision à l'assemblage),
> mais les cotes de l'écran changent d'un vendeur à l'autre. **Imprime d'abord la pièce
> de test** (`deck_fit_test.stl`, une demi-heure) avant le boîtier complet.

## Matériel

| Pièce | Détail | Prix indicatif |
| --- | --- | --- |
| ESP32-S3 Super Mini | 22,5 × 18 mm, USB-C. Une ESP32-S3 DevKitC-1 marche aussi (mêmes broches) mais ne rentre pas dans le berceau | 4 à 6 € |
| Écran 3,5" SPI ST7796, 480 × 320 | Module « 3.5 inch SPI », circuit d'environ 98 × 55,5 mm. Le tactile, s'il y en a un, n'est pas utilisé | 12 à 18 € |
| 7 boutons tactiles 6 × 6 mm, hauteur 5 mm | Croix (4), OK, Retour, MODE | 1 € |
| Connecteur femelle 1 × 4, pas de 2,54 mm | La prise vers le Flipper, sur le dessus du boîtier | |
| 4 fils Dupont mâle-mâle, 20 cm | Du boîtier au port GPIO du Flipper | |
| Diode Schottky 1N5817 (ou 1N5819) | Protège le Flipper quand l'ESP32 est aussi branchée en USB | |
| 4 vis M3 × 20, tête cylindrique | Fermeture du boîtier, vissées dans le plastique | |
| Fil fin, adhésif double face, un peu de colle | | |
| Filament | Environ 80 g de PLA ou PETG beige ; orange et noir pour les boutons et le cadre si tu veux | |

## Impression

Fichiers prêts à imprimer dans [`case/stl/`](case/stl), déjà posés dans le bon sens.
Couche de 0,2 mm, 3 périmètres, remplissage 15 à 20 %, **sans supports**.

| Fichier | Pièce | Conseil |
| --- | --- | --- |
| `deck_fit_test.stl` | Morceau de face avant autour de l'écran | À imprimer en premier : l'écran doit s'y poser à plat, centré dans la fenêtre |
| `deck_front.stl` | Coque avant | Face avant sur le plateau. Active la compensation de « pied d'éléphant » pour que les boutons coulissent bien |
| `deck_back.stl` | Coque arrière | Dos sur le plateau |
| `deck_carrier.stl` | Plaque des boutons | À plat |
| `deck_dpad.stl`, `deck_btn_ok.stl`, `deck_btn_back.stl` | Croix, OK, Retour | Dessus du bouton sur le plateau. Noir, orange et noir sur la photo |
| `deck_btn_mode.stl` | Bouton latéral MODE | À plat |
| `deck_bezel.stl` | Cadre noir autour de l'écran (facultatif) | Se colle dans le creux de la face avant |

Le logo `//// FLIPVERSE` est gravé en creux : un coup de feutre peinture orange dans les
traits, ou un changement de filament à 0,6 mm si ton imprimante le permet.

Tout est paramétrique dans [`case/flipverse_deck.scad`](case/flipverse_deck.scad)
(OpenSCAD) : mesure ton écran au pied à coulisse et corrige `pcb_w`, `pcb_h`, `glass_t`,
`aa_dx` et `aa_dy` en haut du fichier, puis exporte à nouveau les pièces (choisis-les dans
`part`, F6 puis F7).

## Câblage

```
                 Flipper Zero (port GPIO)
      broche 1 (5V)  broche 11 (GND)  broche 13 (TX)  broche 14 (RX)
            |              |               |               |
        [ 5V ]         [ GND ]          [ TX ]          [ RX ]     prise 1 x 4 du boîtier
            |              |               |               |
   1N5817 ->|-             |               |               |
            |              |               |               |
          5V             GND            GPIO 44         GPIO 43    ESP32-S3 Super Mini
```

Vu de face, la prise sur le dessus du boîtier se lit de gauche à droite **5V, GND, TX, RX**
(repères gravés au dos). TX et RX portent le nom de la broche du Flipper à laquelle ils vont.
N'importe quelle masse du Flipper convient (broches 8, 11 ou 18).

| Écran 3,5" | ESP32-S3 |
| --- | --- |
| VCC | 5V (derrière la diode) si le module indique « 3.3V-5V » ; sinon 3V3 |
| GND | GND |
| CS | GPIO 10 |
| RESET | GPIO 8 |
| DC / RS | GPIO 9 |
| SDI (MOSI) | GPIO 11 |
| SCK | GPIO 12 |
| LED | GPIO 7 (luminosité) |
| SDO (MISO), T_… | non connectés |

| Bouton | ESP32-S3 |
| --- | --- |
| Haut | GPIO 1 |
| Bas | GPIO 2 |
| Gauche | GPIO 3 |
| Droite | GPIO 4 |
| OK | GPIO 5 |
| Retour | GPIO 6 |
| MODE (sur le côté) | GPIO 13 |

Chaque bouton va de sa broche à la masse : une patte sur le GPIO, la patte opposée sur un fil
de masse commun. Pas de résistance, celles de l'ESP32 suffisent. Les broches se changent
dans [`firmware/src/board.h`](firmware/src/board.h).

**Alimentation** : quand l'option *Big screen* est active, le Flipper allume le 5 V de sa
broche 1 et alimente tout le boîtier par le même câble (environ 200 mA ; compte quelques
heures sur la batterie du Flipper). Tu peux aussi brancher le boîtier en USB-C : la diode
évite alors que les deux alimentations se battent. Sans diode, ne branche jamais les deux
en même temps.

## Montage

1. **Firmware d'abord** : programme l'ESP32 avant de la souder (voir plus bas).
2. **Boutons** : enfonce les 6 boutons tactiles dans la plaque, pattes dans les trous, et
   replie-les au dos. Soude un fil de masse commun et un fil par bouton.
3. **Face avant** posée à l'envers : glisse la croix, OK et Retour dans leurs trous, puis
   pose la plaque sur ses quatre plots (les ergots la centrent). Les poussoirs des boutons
   tactiles doivent être face aux tiges des boutons.
4. **MODE** : passe le bouton latéral par l'intérieur dans la fente du côté droit, puis
   adosse un bouton tactile au petit support, pattes dans les quatre trous.
5. **Écran** : pose-le vitre contre la fenêtre, entre les quatre coins. Soude les fils
   directement sur ses broches (pas de connecteur Dupont : il n'y a pas la place) ou coupe
   ses broches courtes.
6. **ESP32** : colle-la au double face dans son berceau, prise USB-C face à l'ouverture
   du bas. Colle la prise 1 × 4 dans la fente du dessus.
7. **Fermeture** : les plots de la coque arrière plaquent l'écran et la plaque des boutons.
   Quatre vis M3 × 20.

## Logiciels

### Firmware de l'ESP32

Avec [PlatformIO](https://platformio.org/) (extension VS Code ou `pip install platformio`) :

```sh
cd deck/firmware
pio run -e supermini_st7796 -t upload
```

Pour un écran 2,8" ILI9341 (320 × 240, pixels ×2), utilise `-e supermini_ili9341` ; le
boîtier, lui, est dessiné pour le 3,5". Si l'image sort en négatif, avec le rouge et le bleu
échangés ou à l'envers, change `DECK_PANEL_INVERT`, `DECK_PANEL_BGR` ou `DECK_ROTATION`
dans `platformio.ini`.

Si la carte n'est pas reconnue au premier envoi, maintiens son bouton BOOT en la branchant.

Sans rien installer : le workflow `.github/workflows/deck.yml` compile le firmware à chaque
push. Dans l'onglet **Actions** du dépôt, section *Artifacts*, récupère
`flipverse_deck_merged.bin` et envoie-le à l'adresse `0x0` avec
[esptool-js](https://espressif.github.io/esptool-js/) dans Chrome ou Edge, carte branchée
en USB. Le même workflow exporte les STL si tu modifies le fichier OpenSCAD.

### Côté Flipper

Les apps compilées depuis ce dépôt ont une ligne **Big screen** dans leur menu principal :

| Valeur | Signification |
| --- | --- |
| OFF | Le port GPIO n'est pas utilisé |
| Wait | Le Flipper écoute, le boîtier ne s'est pas encore annoncé |
| ON | Le boîtier affiche l'écran de l'app |
| Busy | Le port série est pris par une autre app : quitte-la, puis coupe et rallume Big screen |

Le choix est mémorisé avec les autres réglages. Tant qu'aucun boîtier ne répond, le Flipper
n'envoie rien sur le port. Le service *Expansion Modules* du firmware est mis en pause
tant que le lien est ouvert, puis relancé. La sortie 5 V est partagée avec le tube Geiger de
Becquerel : le dernier des deux qui s'arrête l'éteint.

## Utilisation

- La croix, **OK** et **Retour** du boîtier font exactement ce que font celles du Flipper
  (appui court, long et répété compris). Les touches du Flipper continuent de marcher.
- **MODE**, appui court : couleurs suivantes (Phosphor, Amber, Flipper, Ice, Paper, Synth).
  Le choix est mémorisé pour chaque app.
- **MODE + Haut / Bas** : luminosité.
- **MODE + Gauche / Droite** : style des pixels (plats, lignes de balayage, points LCD).

Le thème *Dark* ou *Light* de l'app se retrouve sur le grand écran : *Dark* donne du texte
allumé sur fond noir, *Light* l'inverse.

## Comment ça marche

L'app s'abonne aux images que la GUI du Flipper envoie à son écran
(`gui_add_framebuffer_callback`) et les transmet à 921 600 bauds par l'USART du port GPIO :
une image complète de 1 024 octets, puis seulement les octets qui changent, avec une image
complète de sécurité toutes les deux secondes. Le boîtier s'annonce toutes les 500 ms ; il
renvoie les appuis de ses boutons, que l'app traite comme ceux du Flipper. Le protocole
est décrit dans [`src/deck_proto.h`](../src/deck_proto.h), partagé par les deux côtés ;
le code est dans [`src/deck.c`](../src/deck.c) et [`firmware/src/main.cpp`](firmware/src/main.cpp).

Les aperçus de ce document se régénèrent avec `python3 deck/tools/make_previews.py`, puis :

```sh
cd deck/case
openscad -o ../img/deck_front.png -D 'part="assembly"' --imgsize=1400,1400 --projection=o --camera=0,58,0,0,0,0,300 --colorscheme=Starnight flipverse_deck.scad
```
