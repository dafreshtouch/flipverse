# Émulateur Flipverse

*[English version](README.md)*

Fait tourner des apps Flipper Zero hors du Flipper, à partir de leur propre code C : les apps
Flipverse de ce dépôt, et **ton app aussi**. Le code est compilé contre un runtime qui fait
ce que fait le firmware (threads, timers, la GUI et ses modules, notifications, carte SD) :
une app tourne sans modification, avec sa vraie boucle `main` :

- **dans un navigateur**, compilée en WebAssembly, sur une page avec l'écran, les touches, la
  LED, le son, la carte SD, l'horloge et le journal de l'app ;
- **en natif**, avec AddressSanitizer et UBSan, pilotée par un script de touches qui
  enregistre des captures : pour les tests et la CI.

L'écran est dessiné avec u8g2 et les cinq polices du firmware, au pixel près.

## Ton app dans l'émulateur

Il faut `clang` et `lld` avec la cible wasm32, une sysroot WASI, Binaryen, Python 3, et
`gcc` pour le natif. Sous Debian ou Ubuntu :

```sh
sudo apt install clang lld wasi-libc binaryen gcc "libclang-rt-$(clang -dumpversion | cut -d. -f1)-dev-wasm32"
git clone https://github.com/dafreshtouch/flipverse
```

Puis donne à `flipemu.py` le dossier de ton app, celui qui contient `application.fam` (comme
pour `ufbt`). Rien à changer dans l'app.

```sh
python3 flipverse/emulator/flipemu.py serve chemin/vers/mon_app
```

ouvre un serveur sur <http://localhost:8000> : la page de l'émulateur avec ton app. À chaque
fichier de l'app enregistré, elle est recompilée et la page la relance ; les erreurs du
compilateur s'affichent dans le journal de la page.

```sh
python3 flipverse/emulator/flipemu.py build chemin/vers/mon_app
```

écrit `mon_app/dist/emulator/<appid>.html` (une page autonome, à ouvrir ou à partager) et
`<appid>.wasm`. Un `.wasm` fait ainsi se dépose aussi sur n'importe quelle page de
l'émulateur Flipverse, par exemple celle jointe à chaque release : il démarre aussitôt, dans
le navigateur.

```sh
python3 flipverse/emulator/flipemu.py run chemin/vers/mon_app ok down down ok wait:20 shot:resultat.png
```

compile l'app en natif avec les sanitizers et joue les touches : `up`, `down`, `left`,
`right`, `ok`, `back` (appui court), `long:ok`, `hold:right:2000` (maintenu 2 s, avec
répétitions), `wait:20` (20 × 50 ms), `shot:fichier.png`, `dump:fichier.bin` (tampon d'écran
brut), `fuzz:500` (appuis au hasard), `restart`. Options : `--time "2026-12-24 21:00:00"`
pour l'horloge, `--sd dossier` pour la carte SD (par défaut
`mon_app/build/emulator/<appid>/sd`). Un plantage, une erreur mémoire ou un comportement
indéfini arrête l'exécution avec un code de sortie non nul : c'est un test pour la CI.

```yaml
- run: sudo apt-get install -y clang lld wasi-libc binaryen "libclang-rt-$(clang -dumpversion | cut -d. -f1)-dev-wasm32"
- run: git clone --depth 1 https://github.com/dafreshtouch/flipverse /tmp/flipverse
- run: python3 /tmp/flipverse/emulator/flipemu.py run . fuzz:300 shot:ecran.png
```

Si `application.fam` contient plusieurs apps, choisis-en une avec `--appid`.

Les deux apps de [examples/](examples/) sont des modèles pour démarrer, et elles se compilent
aussi avec ufbt :

| Exemple | Montre |
| --- | --- |
| [hello_flipper](examples/hello_flipper/) | La boucle classique : view port, file de messages alimentée par le callback d'entrée et un timer, mutex, notifications, un fichier dans le dossier de données de l'app, une icône de `fap_icon_assets` |
| [widgets_tour](examples/widgets_tour/) | Une app plus grande : ViewDispatcher et SceneManager, Submenu, VariableItemList (avec une ligne verrouillée), TextInput, Popup avec délai, DialogEx, TextBox, Widget, une View maison avec une icône animée, le navigateur de fichiers et une boîte de message |

### Dans la page

- **Touches** : flèches, Entrée ou Espace (OK), Échap ou Retour arrière (Retour), ou les
  boutons de l'appareil. Le service d'entrée produit les événements du Flipper : `Press`,
  `Short` au relâchement, `Long` à 300 ms, puis `Repeat` toutes les 150 ms, puis `Release`.
- **Journal** : `FURI_LOG_*`, `printf`, et chaque appel que l'émulateur ne fait pas.
- **Carte SD** : partagée par toutes les apps et gardée dans le navigateur ; les fichiers se
  lisent, se modifient, s'ajoutent et se suppriment. `/data` et `/assets` sont les dossiers
  de l'app, comme sur le Flipper.
- **Horloge** : l'heure locale de l'ordinateur, ou une heure choisie qui avance de × 1 à × 3600.
- **Exécution** : son (une onde carrée, comme le buzzer), pause, pas de 50 ms, relance,
  captures.
- Un plantage (`furi_crash`, `furi_check`, une trappe WebAssembly) affiche son message sur
  l'écran, avec les noms des fonctions C dans la console du navigateur.

## Ce que fait le runtime

| Partie | Dans l'émulateur |
| --- | --- |
| furi | threads (`furi_thread_*`, flags, join), files de messages, mutex (récursifs aussi), sémaphores, event flags, timers (un thread des timers, comme FreeRTOS), records, pubsub, `FuriString`, logs, `furi_delay_*`, `furi_get_tick` |
| HAL | RTC et `DateTime`, nombres aléatoires, haut-parleur, vibreur, LED et rétroéclairage, batterie et version |
| GUI | couches de `Gui` (Desktop, Window sous la barre d'état, Fullscreen), view ports, canvas (polices, alignements, cadres, disques, triangles, XBM, icônes, rotations, mode bitmap), `elements_*`, dessin direct |
| Vues | `View` avec modèles (`with_view_model`), `ViewDispatcher` (événements custom, navigation, tick), `ViewHolder`, `SceneManager` |
| Modules | Submenu, VariableItemList, TextInput (le clavier du firmware), ByteInput (simplifié), Popup, DialogEx, TextBox, Widget, Loading, EmptyScreen |
| Notifications | les messages et séquences du firmware (LED, vibreur, notes, délais, rétroéclairage), joués par leur propre thread et remis à zéro à la fin sauf `message_do_not_reset` |
| Stockage | fichiers, dossiers, `stat`, copie, renommage, suppression, migration, `/ext`, `/int`, `/any`, `/data`, `/assets` ; les `fap_file_assets` sont copiés dans `/ext/apps_assets/<appid>` |
| Dialogues | `dialog_message_show`, `dialog_file_browser_show` |
| Icônes | les PNG de `fap_icon_assets` deviennent `I_<nom>`, les dossiers d'images avec `frame_rate` deviennent `A_<nom>`, comme avec fbt |
| libc | wasi-libc dans le navigateur, glibc en natif ; `rand()` est celui de newlib, celui du Flipper : une graine donne les mêmes nombres partout |

**Non émulé** : GPIO, Sub-GHz, NFC, RFID, infrarouge, iButton, Bluetooth, USB, le loader, la
CLI, `FlipperFormat` et les streams. Leurs appels se lient quand même : ils écrivent une fois
`… is not emulated` dans le journal et renvoient 0, et l'app continue (un fichier
`FlipperFormat` ne s'ouvre pas, l'app garde ses valeurs par défaut). Un en-tête que
l'émulateur n'a pas arrête la compilation, et le compilateur le nomme : `sdk/` contient les
en-têtes des parties ci-dessus, et `flipper_format/flipper_format.h`. Une icône du firmware
(`I_DolphinWait_61x59`…) n'est pas fournie, les dessins du firmware étant sous GPL : elle est
dessinée comme un cadre pointillé de sa taille. `flipemu.py` liste tout cela à la
compilation.

Différences à connaître :

- Les threads sont **coopératifs** : un thread tourne jusqu'à ce qu'il attende (file,
  mutex, délai, flags, timer). Une boucle qui interroge le SDK sans attendre est mise en
  pause de temps en temps, mais un pur calcul qui n'appelle jamais le SDK bloque la page
  jusqu'à sa fin.
- Les piles font 8 fois le `stack_size` du manifeste (32 Ko au moins) : les trames
  WebAssembly sont plus grosses que celles de l'ARM. Un débordement de pile n'est donc pas
  détecté.
- Dans le navigateur, le temps est celui de la page ; en natif il est virtuel et avance
  d'attente en attente : une exécution prend quelques millisecondes et donne toujours les
  mêmes images.
- Absents : orientation verticale de l'écran, icônes de la barre d'état, clignotement de la
  LED (la couleur reste allumée), extinction automatique du rétroéclairage.

## Apps Flipverse

`build.py` compile les apps de ce dépôt (lues dans le `application.fam` de la racine) et les
exemples, avec le même compilateur que `flipemu.py` :

```sh
python3 emulator/build.py            # emulator/dist/flipverse-emulator.html, toutes les apps
python3 emulator/build.py --native   # emulator/build/native/<appid>
python3 emulator/build.py --test     # tous les tests ci-dessous
python3 emulator/screens.py          # docs/screens/*.png depuis le natif (Pillow)
```

`--test` lance :

1. une **compilation stricte** de chaque source comme ufbt (32 bits, `-Werror`,
   `-Wdouble-promotion`…) ;
2. `tests/celestial_test.py` et `tests/moon_test.py` : les calculs du ciel de Sextant, et la
   Lune, le Soleil et les éclipses de Space Shuttle, contre PyEphem (`pip install ephem`) et le
   catalogue d'éclipses de la NASA ;
3. un **test de fumée** de chaque app : 800 appuis au hasard en natif, trois graines, avec
   AddressSanitizer et UBSan ;
4. une **comparaison** : le même script de touches en WebAssembly (Node,
   `tests/wasm_run.js`) et en natif doit donner des images identiques, bit pour bit.

## Fonctionnement

```text
mon_app/application.fam ─> flipemu.py ─> sources de l'app + icônes et point d'entrée générés
                                        + runtime/ (le SDK) + third_party/u8g2
         clang wasm32 ─> wasm-opt --asyncify ─> <appid>.wasm (+ section de métadonnées "flipverse")
                                               ─> web/index.html + web/runtime.js = la page
         gcc + ASan/UBSan + native/run.c ─────> exécutable natif
```

Le runtime tourne sur un seul fil d'exécution. Chaque thread furi a sa propre pile C. Quand
un thread attend, le runtime appelle `host_yield()` : dans le navigateur, `runtime.js`
déroule la pile WebAssembly avec [Asyncify de Binaryen](https://github.com/WebAssembly/binaryen)
et la reconstruit quand l'ordonnanceur (`runtime/sched.c`) reprend le thread ; en natif c'est
un `swapcontext`. Les services GUI, entrées, timers et notifications sont aussi des threads :
les callbacks de dessin et d'entrée tournent là où le firmware les fait tourner.

| Chemin | Rôle |
| --- | --- |
| `flipemu.py` | Compile une app (WebAssembly, natif), génère ses icônes, la sert |
| `build.py` | Apps Flipverse et exemples : page, exécutables natifs, tests |
| `sdk/` | Les en-têtes du SDK qu'une app inclut (`furi.h`, `gui/…`, `notification/…`, `storage/storage.h`…), mêmes noms et signatures |
| `runtime/` | Le runtime : `sched.c` threads, `sync.c` files et mutex, `timer.c`, `string.c`, `hal.c`, `canvas.c`, `elements.c`, `gui.c` (services GUI et entrées), `view.c`, `modules/`, `notification.c`, `storage.c`, `dialogs.c`, `app.c` |
| `runtime/host.h` | La frontière entre le runtime et son hôte (navigateur ou natif) |
| `web/runtime.js` | Hôte du navigateur : ordonnancement Asyncify, carte SD, imports ; tourne aussi sous Node |
| `web/index.html` | La page |
| `native/run.c` | Hôte natif : coroutines, horloge virtuelle, script de touches, PNG |
| `examples/` | Apps d'exemple |
| `tests/` | `wasm_run.js` (exécution WebAssembly sans écran), `celestial_test.py`, `moon_test.py` et leurs pilotes |
| `screens.py` | Les captures de `docs/screens/` |
| `third_party/u8g2/` | u8g2 2.35.30 (BSD 2 clauses), réduit aux fichiers et aux cinq polices utiles |

L'émulateur est sous licence MIT comme le reste de Flipverse. Le runtime a été écrit pour
l'émulateur d'après le comportement documenté du SDK ; il ne contient pas de code du firmware.
