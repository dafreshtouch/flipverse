# Émulateur Flipverse

Fait tourner toutes les apps hors du Flipper Zero, à partir du vrai code de `src/`, pour voir
un changement tout de suite : dans un navigateur (WebAssembly), ou en natif pour les
captures d'écran et les tests.

```sh
python3 emulator/build.py            # page web : emulator/dist/flipverse-emulator.html
python3 emulator/build.py --test     # compilation stricte + natif + test de fumée de chaque app
python3 emulator/build.py --app space_shuttle   # une seule app
```

Dépendances : `clang` avec la cible wasm32, `lld`, une sysroot WASI et `gcc` pour le natif.
Sous Debian ou Ubuntu :

```sh
sudo apt install clang lld wasi-libc libclang-rt-18-dev-wasm32 gcc-multilib
```

## Principe

```text
application.fam ──> build.py ──> pour chaque app : ses fichiers de src/ (sauf main.c)
                                  + src/emu.c (qui inclut src/main.c de l'app)
                                  + src/furi.c, src/canvas.c, third_party/u8g2
                                  ──> build/wasm/<appid>.wasm ──> dist/flipverse-emulator.html
                                  ──> build/native/<appid>   (ASan + UBSan)
```

- **Les sources viennent de `application.fam`** : l'émulateur compile exactement ce que
  ufbt compile. Une app ou un fichier ajouté au manifeste y apparaît sans rien changer ici.
- **`src/main.c` est réutilisé** : `src/emu.c` l'inclut, ce qui donne accès à ses fonctions
  `static` (réglages, lignes du terminal, son). Seule la boucle d'événements de `hh_main()`
  est remplacée : l'hôte appelle `emu_tick()` toutes les 50 ms, `emu_input()` à chaque
  événement de touche et `emu_draw()` pour obtenir l'écran.
- **`sdk/`** contient les en-têtes du SDK Flipper utilisés par l'app (`furi.h`,
  `gui/canvas.h`, `input/input.h`…), avec les mêmes noms et signatures.
- **`src/canvas.c`** dessine avec u8g2 configuré comme le firmware : tampon 128 × 64, polices
  transparentes, mêmes polices (`helvB08`, `haxrcorp4089`, `profont11`, `profont22`, `5x7`),
  mêmes règles d'alignement. Le rendu est identique au pixel près.
- **`src/furi.c`** branche le reste sur l'hôte (`src/host.h`) : horloge et tick, haut-parleur,
  LED et vibreur, fichiers de la carte SD.
- Le code est compilé avec `-funsigned-char`, comme sur le processeur ARM du Flipper.

| Fichier | Rôle |
| --- | --- |
| `build.py` | Lit `application.fam`, compile en WebAssembly ou en natif, assemble la page, lance le test de fumée |
| `src/emu.c` | Points d'entrée `emu_*`, inclut le `main.c` de l'app |
| `src/furi.c` | Services Flipper : temps, RTC, haut-parleur, notifications, carte SD, et des no-op pour les threads |
| `src/canvas.c` | API `canvas_*` du Flipper sur u8g2 |
| `src/host.h` | Interface avec l'hôte : importée de JavaScript dans le navigateur, en C pour le natif |
| `sdk/` | En-têtes du SDK Flipper (sous-ensemble) |
| `web/index.html` | La page : écran, touches, horloge, son, carte SD ; `build.py` y insère les modules |
| `native/run.c` | Hôte natif : script de touches, captures PNG, appuis aléatoires |
| `screens.py` | Régénère les captures de `docs/screens/` (une planche par app), avec Pillow |
| `tests/celestial_test.py` | Vérifie `src/celestial.c` (calculs du ciel de Sextant) contre PyEphem ; `tests/celestial_driver.c` l'expose |
| `third_party/u8g2/` | u8g2 2.35.30 (BSD 2 clauses), réduit aux fichiers et aux cinq polices utiles |

Les sorties (`build/`, `dist/`) ne sont pas suivies par git.

## Page web

La page est un seul fichier HTML : un module WebAssembly par app (60 à 125 Ko chacun) y sont
intégrés en base64. Elle s'ouvre directement dans un navigateur, sans serveur.

- **Touches** : flèches, Entrée ou Espace (OK), Échap ou Retour arrière (Retour), ou les
  boutons à l'écran. Mêmes événements que le service d'entrée du Flipper : `Press`, `Short`
  au relâchement, `Long` à 300 ms, puis `Repeat` toutes les 150 ms.
- **Horloge** : l'heure de l'ordinateur, ou une heure choisie qui avance à × 1, × 60, × 600
  ou × 3600 (pratique pour les marées, les passages de l'ISS, le Pomodoro).
- **Carte SD** : `apps_data/flipverse/`, partagée par toutes les apps et gardée dans le
  navigateur. `tle.txt` y est copié au premier lancement ; `terminal.txt` se crée et s'édite
  dans la page.
- **Son** : une onde carrée, comme le buzzer du Flipper (à activer, le navigateur l'exige).
- **Exécution** : pause, tick par tick, relance, captures de l'écran.
- L'adresse `#flippywood`, `#skywave`, `#space-shuttle`, `#marlin`, `#sextant`, `#afterglow`,
  `#chronoflip` ou `#ohm-sweet-ohm` ouvre une app.

## Natif

`build/native/<appid>` joue un script de touches et enregistre des captures :

```sh
emulator/build/native/marlin --time "2026-12-24 08:00:00" --sd /tmp/sd \
    down ok wait:20 shot:courbe.png hold:right:1500 shot:courbe-plus-tard.png
```

| Option | Rôle |
| --- | --- |
| `--time "AAAA-MM-JJ HH:MM:SS"` | Heure du Flipper au départ (défaut : 2026-11-30 21:00:00) |
| `--seed N` | Graine du générateur aléatoire |
| `--sd DOSSIER` | Dossier qui sert de carte SD (défaut : `build/sd`) |
| `--scale N` | Agrandissement des captures (défaut : 4) |

| Étape | Effet |
| --- | --- |
| `up` `down` `left` `right` `ok` `back` | Appui court |
| `long:KEY` | Appui long |
| `hold:KEY:MS` | Touche maintenue, avec répétitions |
| `wait:N` | N ticks de 50 ms |
| `shot:FICHIER.png` | Capture de l'écran |
| `fuzz:N` | N appuis aléatoires, avec des ticks entre eux |
| `restart` | Relance l'app si elle a été quittée |

`--test` vérifie aussi les calculs du ciel de Sextant contre PyEphem
(`tests/celestial_test.py`, ignoré si PyEphem n'est pas installé : `pip install ephem`).
Il compile d'abord chaque fichier de `src/` comme la chaîne du firmware (32 bits, `-Os`,
`-Werror`, `-Wdouble-promotion`, `-Wformat-truncation`) : ufbt refuse le moindre
avertissement, autant le voir avant la CI (il faut `gcc-multilib`). Puis il lance chaque app
avec trois graines et 800 appuis aléatoires sous AddressSanitizer et UBSan ; il échoue à la
première erreur mémoire ou au premier comportement indéfini. La CI (`build.yml`) le lance à
chaque push et publie la page web en artifact.

## Captures pour la documentation

```sh
python3 emulator/build.py --native && python3 emulator/screens.py
```

Chaque app joue six scripts de touches à date et graine fixes ; `docs/screens/<appid>.png`
réunit les six écrans et `docs/screens/apps.png` les menus de toutes les apps. Les images ne changent que
si le dessin d'une app change.

## Limites

- Les écrans qui dépendent du temps réel du Flipper (son des stations radio, Pomodoro)
  tournent au rythme des ticks de la page : un onglet en arrière-plan ralentit.
- Le rétroéclairage, la batterie et la radio du Flipper ne sont pas émulés.
- La mémoire n'est pas limitée comme sur le Flipper : une app qui manque de RAM sur le
  Flipper peut tourner ici. Les tailles du README viennent du Flipper.
