# Travaux d'autres auteurs

Flipverse est sous [licence MIT](LICENSE). Le dépôt contient aussi du code, des polices et
des données d'autres auteurs, qui gardent leur licence. Ce fichier les liste, avec les
mentions que leurs licences demandent.

| Élément | Où | Auteur | Licence |
| --- | --- | --- | --- |
| u8g2 2.35.30 (code) | `emulator/third_party/u8g2/` | Oliver Kraus | BSD 2 clauses |
| Police Helvetica Bold 8 (`helvB08`) | `emulator/third_party/u8g2/u8g2_fonts.c` | Adobe Systems, Digital Equipment Corporation | Licence X11 d'Adobe et DEC |
| Police HaxrCorp 4089 | idem | sahwar | CC BY-SA 3.0 |
| Polices ProFont 11 et 22 | idem | Carl Osterwald, Stephen C. Gilardi, Andrew Welch | MIT |
| Police 5x7 (X11 misc-fixed) | idem | projet X11 | Domaine public |
| Masque terre / mer | `src/worldmap.c` | Todd Karin (global-land-mask), d'après les données GLOBE de la NOAA | MIT |

Les cinq polices sont celles du firmware du Flipper Zero. Les `.fap` ne les contiennent pas
(le firmware les fournit) ; seul l'émulateur les embarque, dans ses sources et dans la page
HTML qu'il produit.

## u8g2

[github.com/olikraus/u8g2](https://github.com/olikraus/u8g2). Fichiers repris tels quels,
sauf `u8g2.h` (déclarations des polices inutilisées retirées) et `u8g2_fonts.c` (réduit aux
cinq polices). Texte complet de la licence, avec celle des polices X11 d'Adobe et DEC :
[emulator/third_party/u8g2/LICENSE](emulator/third_party/u8g2/LICENSE).

```text
Copyright (c) 2016, olikraus@gmail.com
All rights reserved.
Licence BSD 2 clauses.
```

## Polices

**Helvetica Bold 8** (`u8g2_font_helvB08_tr`)

```text
Copyright 1984-1989, 1994 Adobe Systems Incorporated.
Copyright 1988, 1994 Digital Equipment Corporation.
```

Licence complète dans [emulator/third_party/u8g2/LICENSE](emulator/third_party/u8g2/LICENSE),
section *X11 Fonts COUR, HELV, NCEN, TIM, SYMB*.

**HaxrCorp 4089** (`u8g2_font_haxrcorp4089_tr`)

The FontStruction “HaxrCorp 4089”
([fontstruct.com/fontstructions/show/192981](https://fontstruct.com/fontstructions/show/192981))
by “sahwar” is licensed under a Creative Commons Attribution Share Alike license
([creativecommons.org/licenses/by-sa/3.0](https://creativecommons.org/licenses/by-sa/3.0/)).
Elle est reprise sans modification, convertie au format u8g2 par le projet u8g2.

**ProFont 11 et 22** (`u8g2_font_profont11_mr`, `u8g2_font_profont22_tn`)

```text
ProFont
MIT License

Copyright (c) 2014 Carl Osterwald, Stephen C. Gilardi, Andrew Welch

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
```

**5x7** (`u8g2_font_5x7_tf`) : « Public domain font. Share and enjoy. »

## global-land-mask

`src/worldmap.c` contient deux masques terre / mer basse résolution (carte 128 × 56 et
globe 256 × 128), générés avec [global-land-mask](https://github.com/toddkarin/global-land-mask),
qui s'appuie sur les données GLOBE de la NOAA.

```text
MIT License

Copyright (c) 2019 Todd Karin

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

## Sources des calculs et des données

Ces travaux ont servi de référence. Leurs méthodes et leurs valeurs publiées sont
réimplémentées dans le code de Flipverse, qui ne contient pas leur code.

| Domaine | Source |
| --- | --- |
| Orbites des satellites | SGP4 d'après D. Vallado, P. Crawford, R. Hujsak, T.S. Kelso, *Revisiting Spacetrack Report #3* (2006) ; éléments orbitaux (TLE) de [CelesTrak](https://celestrak.org) |
| Planètes | Éléments képlériens approchés de E.M. Standish (JPL), valables de 1800 à 2050 |
| Heure de Mars | M. Allison et M. McEwen (2000), algorithme de Mars24 (NASA GISS) |
| Voyager | Distances publiées par la NASA (JPL) |
| Marées | Constantes harmoniques de *Harmonic tidal predictions*, Infrastructuur in het Leefmilieu 1/99 (VLIZ 220039) ; calage sur les Getijtafels 2025 de la Vlaamse Hydrografie |
| Stations radio | Horaires de la lettre *Numbers & Oddities* n° 349 (octobre 2026), d'après les relevés de [Priyom](https://priyom.org) |
| Étoiles (Sextant) | Coordonnées J2000 et magnitudes du catalogue d'étoiles de [PyEphem](https://rhodesmill.org/pyephem/) (d'après Hipparcos et le Yale Bright Star Catalog), extraites par `tools/gen_stars.py` ; PyEphem sert aussi à vérifier les calculs, il n'est pas embarqué |
| Ciel et Soleil (Sextant) | J. Meeus, *Astronomical Algorithms* (précession, temps sidéral, Soleil, Lune) ; réfraction de G. G. Bennett (1982) |
| Étoiles filantes | Valeurs moyennes du calendrier de l'[International Meteor Organization](https://www.imo.net) |
| Navigation (Marlin) | Portée géographique 2,08 × √h ; échelle de Beaufort et hauteurs de vagues de l'OMM |

## Flipper Zero

Les apps utilisent l'API du firmware du Flipper Zero (firmware officiel et Momentum, sous
licence GPL-3.0), chargée au lancement par le Flipper. Les en-têtes de `emulator/sdk/` et le
runtime de `emulator/runtime/` ont été écrits pour l'émulateur : ils ne reprennent que les
noms, les signatures et le comportement documenté de cette API, sans code du firmware. Les
icônes du firmware ne sont pas fournies : l'émulateur dessine un cadre à leur place.

## Outils de l'émulateur

Les modules WebAssembly embarquent [wasi-libc](https://github.com/WebAssembly/wasi-libc)
(dérivée de musl, licence MIT, et Apache 2.0 avec exception LLVM pour une partie). Ils sont
transformés par [Binaryen](https://github.com/WebAssembly/binaryen) (`wasm-opt --asyncify`,
Apache 2.0), un outil de compilation qui n'est pas distribué avec le projet.

Flipper Zero est une marque de Flipper Devices Inc. Flipverse est un projet indépendant,
sans lien avec Flipper Devices.
