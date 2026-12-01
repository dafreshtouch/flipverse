# Émulateur Flipverse

*[English version](README.md)*

Fait tourner des apps Flipper Zero hors du Flipper, à partir de leur propre code C : les apps
Flipverse de ce dépôt, et **ton app aussi**. Le code est compilé contre un runtime qui fait
ce que fait le firmware (threads, timers, la GUI et ses modules, notifications, carte SD) :
une app tourne sans modification, avec sa vraie boucle `main` :

- **dans un navigateur**, compilée en WebAssembly, sur une page avec l'écran, les touches, la
  LED, le son, la carte SD, l'horloge et le journal de l'app, et les capteurs simulés quand
  l'app se sert du connecteur GPIO ou de la radio Sub-GHz ;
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
brut), `fuzz:500` (appuis au hasard), `restart`, `sim:CLÉ=VALEUR` (un paramètre du
[matériel simulé](#matériel-simulé), par exemple `sim:cpm=500` ou `sim:unplug=1`),
`expect:CLÉ=VALEUR` ou `expect:CLÉ>=VALEUR` (arrête avec le code de sortie 3 si ce paramètre
n'a pas cette valeur, par exemple `expect:deck_link=1` ; l'exécution WebAssembly
`tests/wasm_run.js` prend les mêmes étapes). Options :
`--time "2026-12-24 21:00:00"` pour l'horloge, `--sd dossier` pour la carte SD (par défaut
`mon_app/build/emulator/<appid>/sd`). Un plantage, une erreur mémoire ou un comportement
indéfini arrête l'exécution avec un code de sortie non nul : c'est un test pour la CI.

```yaml
- run: sudo apt-get install -y clang lld wasi-libc binaryen "libclang-rt-$(clang -dumpversion | cut -d. -f1)-dev-wasm32"
- run: git clone --depth 1 https://github.com/dafreshtouch/flipverse /tmp/flipverse
- run: python3 /tmp/flipverse/emulator/flipemu.py run . fuzz:300 shot:ecran.png
```

Si `application.fam` contient plusieurs apps, choisis-en une avec `--appid`.

Les trois apps de [examples/](examples/) sont des modèles pour démarrer, et elles se compilent
aussi avec ufbt :

| Exemple | Montre |
| --- | --- |
| [hello_flipper](examples/hello_flipper/) | La boucle classique : view port, file de messages alimentée par le callback d'entrée et un timer, mutex, notifications, un fichier dans le dossier de données de l'app, une icône de `fap_icon_assets` |
| [widgets_tour](examples/widgets_tour/) | Une app plus grande : ViewDispatcher et SceneManager, Submenu, VariableItemList, TextInput, Popup avec délai, DialogEx, TextBox, Widget, une View maison avec une icône animée, le navigateur de fichiers et une boîte de message |
| [hardware_tour](examples/hardware_tour/) | Le connecteur GPIO : un scanner I2C (broches 15 et 16) qui nomme les capteurs qu'il connaît d'après leur registre d'identité, la sortie 5 V de la broche 1 commandée par le service power, et un compteur d'impulsions sur A7 (broche 2) avec un callback d'interruption qui ne fait que compter, après avoir mis en pause le service Expansion du firmware qui partage sa ligne d'interruption. Retour coupe le 5 V, retire le callback et relance le service Expansion |

### Dans la page

- **Touches** : flèches, Entrée ou Espace (OK), Échap ou Retour arrière (Retour), ou les
  boutons de l'appareil. Le service d'entrée produit les événements du Flipper : `Press`,
  `Short` au relâchement, `Long` à 300 ms, puis `Repeat` toutes les 150 ms, puis `Release`.
- **Journal** : `FURI_LOG_*`, `printf`, et chaque appel que l'émulateur ne fait pas.
- **Carte SD** : partagée par toutes les apps et gardée dans le navigateur ; les fichiers se
  lisent, se modifient, s'ajoutent et se suppriment. `/data` et `/assets` sont les dossiers
  de l'app, comme sur le Flipper. Sur la page Flipverse, elle démarre avec les fichiers du
  dossier `data/` du dépôt : `tle.txt` et `tle_ham.txt` dans `apps_data/flipverse/`, et
  `apps_data/flipverse/tides/` avec le `README.txt` de Marlin et une table de marée
  `Example.csv`.
- **Horloge** : l'heure locale de l'ordinateur, ou une heure choisie qui avance de × 1 à × 3600.
- **Exécution** : son (une onde carrée, comme le buzzer), pause, pas de 50 ms, relance,
  captures.
- **Capteurs** : un quatrième panneau, qui apparaît dès que l'app touche au matériel (bus I2C,
  interruptions GPIO, sortie 5 V, radio Sub-GHz, port série), avec les [paramètres](#matériel-simulé) des
  appareils qu'elle utilise : curseurs et interrupteurs pour le monde qu'ils mesurent (la
  montée du planeur, les séismes, la radioactivité, la sonde…), un interrupteur qui débranche
  tout, et les mesures en direct (altitude, impulsions, altitude et distance de la sonde,
  niveau du signal).
- Un plantage (`furi_crash`, `furi_check`, une trappe WebAssembly) affiche son message sur
  l'écran, avec les noms des fonctions C dans la console du navigateur.

## Ce que fait le runtime

| Partie | Dans l'émulateur |
| --- | --- |
| furi | threads (`furi_thread_*`, flags, join), files de messages, stream buffers (`FuriStreamBuffer`), mutex (récursifs aussi), sémaphores, event flags, timers (un thread des timers, comme FreeRTOS), records, pubsub, `FuriString`, logs, `furi_delay_*`, `furi_get_tick` |
| HAL | RTC et `DateTime`, nombres aléatoires, haut-parleur, vibreur, LED et rétroéclairage, batterie et version |
| Matériel | le connecteur GPIO (`furi_hal_gpio.h`, les broches `gpio_ext_*` de `furi_hal_resources.h`) : modes, lectures, écritures et callbacks d'interruption ; le bus I2C externe (`furi_hal_i2c.h`) : prise et libération vérifiées, adresses 7 bits décalées d'un bit vers la gauche, avec un indice dans le journal quand une adresse ne l'est pas ; la sortie 5 V (OTG) par `furi_hal_power` ou le service power (`power/power_service/power.h`) ; le service Expansion (`expansion/expansion.h`), qui tient la ligne d'interruption 7 jusqu'à `expansion_disable()` ; le récepteur Sub-GHz (`furi_hal_subghz.h`, réception seulement) : fréquence, préréglages (`lib/subghz/devices/cc1101_configs.h`), RSSI et capture asynchrone ; les ports série (`furi_hal_serial.h`, `furi_hal_serial_control.h`) : prise et libération, vitesse, envoi, réception asynchrone en mode interruption ; les callbacks d'image de la GUI (`gui_add_framebuffer_callback`), qui reçoivent chaque image. Les appareils branchés dessus sont [simulés](#matériel-simulé) |
| GUI | couches de `Gui` (Desktop, Window sous la barre d'état, Fullscreen), view ports, canvas (polices, alignements, cadres, disques, triangles, XBM, icônes, rotations, mode bitmap), `elements_*`, dessin direct |
| Vues | `View` avec modèles (`with_view_model`), `ViewDispatcher` (événements custom, navigation, tick), `ViewHolder`, `SceneManager` |
| Modules | Submenu, VariableItemList, TextInput (le clavier du firmware), ByteInput (simplifié), Popup, DialogEx, TextBox, Widget, Loading, EmptyScreen |
| Notifications | les messages et séquences du firmware (LED, vibreur, notes, délais, rétroéclairage), joués par leur propre thread et remis à zéro à la fin sauf `message_do_not_reset` |
| Stockage | fichiers, dossiers, `stat`, copie, renommage, suppression, migration, `/ext`, `/int`, `/any`, `/data`, `/assets` ; les `fap_file_assets` sont copiés dans `/ext/apps_assets/<appid>` |
| Dialogues | `dialog_message_show`, `dialog_file_browser_show` |
| Icônes | les PNG de `fap_icon_assets` deviennent `I_<nom>`, les dossiers d'images avec `frame_rate` deviennent `A_<nom>`, comme avec fbt |
| libc | wasi-libc dans le navigateur, glibc en natif ; `rand()` est celui de newlib, celui du Flipper : une graine donne les mêmes nombres partout |

**Non émulé** : SPI, NFC, RFID, infrarouge, iButton, Bluetooth, USB, l'émission radio, le
loader, la CLI, `FlipperFormat` et les streams de la toolbox. Leurs appels se lient quand
même : ils écrivent une fois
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
- Les callbacks d'interruption GPIO et le callback de capture Sub-GHz tournent en **mode
  interruption**, comme sur un Flipper : un appel bloquant, un mutex ou un `FURI_LOG_*` y fait
  planter l'app avec un message (un envoi dans un stream buffer n'attend pas). De même pour un
  transfert I2C sans `furi_hal_i2c_acquire`, un bus pris deux fois et la libération d'un bus
  qui n'est pas pris. Le matériel resté allumé quand l'app se termine (bus encore pris,
  callback d'interruption encore en place, sortie 5 V allumée, réception Sub-GHz en cours,
  service Expansion encore coupé) est signalé dans le journal.
- Les lignes d'interruption sont partagées comme sur le STM32 : une ligne EXTI par numéro de
  broche, et le firmware tient la ligne 3 (bouton OK), la ligne 6 (bouton Down) et la ligne 7
  (le service Expansion qui écoute l'UART RX, broche 14). `furi_hal_gpio_add_int_callback`
  sur une ligne prise fait planter l'app avec la raison, comme sur un vrai Flipper : une
  interruption sur A7 demande d'abord `expansion_disable()` (`expansion/expansion.h`, record
  `RECORD_EXPANSION`), puis `expansion_enable()` après.
- Absents : orientation verticale de l'écran, icônes de la barre d'état, clignotement de la
  LED (la couleur reste allumée), extinction automatique du rétroéclairage.

### Matériel simulé

Les appareils répondent registre par registre, comme les vraies puces :

- un capteur de pression **BMP280** à l'adresse I2C 0x76 (`runtime/sim_bmp280.c`) : ses
  valeurs brutes sont l'inverse exact de la compensation de la fiche technique, si bien
  qu'une app retrouve la pression et la température simulées au pascal près. Il suit un
  planeur qui enroule des thermiques, ou une montée régulière ;
- un accéléromètre **MPU6050** à l'adresse I2C 0x68 (`runtime/sim_mpu6050.c`), avec sa
  FIFO : posé un peu de travers, avec un peu de bruit du sol, et un séisme de temps en temps
  (une onde P, puis l'onde S, plus forte) ;
- un **tube Geiger** sur A7 : des impulsions au hasard (loi de Poisson) au rythme choisi,
  seulement quand la sortie 5 V est allumée ;
- une **radiosonde RS41** (`runtime/sim_rs41.c`) : lâchée d'Uccle 35 minutes avant le
  démarrage de l'émulateur, elle monte à 5 m/s, éclate à 30 km et redescend sous son
  parachute, emportée par le courant-jet. Ses trames sont encodées octet par octet, une par
  seconde, et envoyées en GFSK avec des erreurs de bits qui dépendent du niveau du signal au
  récepteur ; calé ailleurs, le récepteur entend du bruit ;
- un **Flipverse Deck**, le boîtier grand écran (`runtime/sim_deck.c`, [`deck/`](../deck/)),
  sur l'USART : il salue le Flipper toutes les 500 ms à la vitesse de `src/deck_proto.h`,
  tient sa propre copie de l'écran à partir des images complètes et des différences qu'il
  reçoit (et redemande une image complète quand il en manque une), et envoie les appuis de
  ses boutons. Avec **Big screen** sur ON, l'app affiche ON dans son menu et le panneau
  Capteurs dit si le boîtier montre exactement l'écran du Flipper ; ses boutons flèches, OK
  et Retour appuient sur les touches du boîtier.

Tout est calculé à partir de l'horloge virtuelle, avec des calculs et des nombres aléatoires
maison (`runtime/sim.c`) : une exécution native et une exécution WebAssembly voient les mêmes
valeurs. Les paramètres se règlent dans le panneau Capteurs de la page, par des étapes
`sim:CLÉ=VALEUR`, ou depuis JavaScript :

| Clés | Règlent |
| --- | --- |
| `unplug` | 1 débranche tous les appareils (le test de fumée le fait en cours de route) |
| `bmp280`, `vario`, `climb`, `alt0`, `qnh`, `temp` | le capteur de pression (0 : absent), une montée régulière au lieu des thermiques, sa vitesse (m/s), l'altitude de départ (m), la pression au niveau de la mer (hPa), la température de l'air (°C) |
| `mpu6050`, `pga`, `quake_every`, `noise`, `tilt_x`, `tilt_y` | l'accéléromètre, l'accélération maximale du sol des séismes (g) et leur période (s), le bruit du sol (mg), l'inclinaison (°) |
| `geiger`, `cpm` | le tube Geiger, la radioactivité (coups par minute) |
| `sonde`, `sonde_mhz` | la radiosonde et sa fréquence (MHz) |
| `deck`, `deck_key` | le Deck (0 : débranché), un appui court sur une de ses touches : 1 Haut, 2 Bas, 3 Droite, 4 Gauche, 5 OK, 6 Retour (revient à 0 une fois envoyé) |
| `otg`, `alt`, `pulses`, `sonde_alt`, `sonde_km`, `rssi` | lecture seule : la sortie 5 V, l'altitude du planeur, les impulsions jusqu'ici, l'altitude de la sonde et sa distance à Bruxelles, le signal au Flipper (dBm) |
| `deck_link`, `deck_frames`, `deck_match` | lecture seule : le Deck affiche une app, les images qu'il a reçues, son écran est exactement celui du Flipper |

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
2. chaque `tests/*_test.py` : les calculs des apps contre des références, chaque test
   compilant le code de l'app avec son `*_driver.c` et s'ignorant lui-même s'il lui manque une
   dépendance :
   - `celestial_test.py` et `moon_test.py` : les calculs du ciel de Sextant, et la Lune, le
     Soleil et les éclipses de Space Shuttle, contre PyEphem (`pip install ephem`) et le
     catalogue d'éclipses de la NASA ;
   - `uplink_test.py` : l'azimut, l'élévation, la vitesse radiale (le décalage Doppler) et les
     passages d'Uplink contre PyEphem ;
   - `squawk_test.py` : l'atmosphère standard contre la table de l'OACI, le triangle des
     vitesses, les composantes du vent sur une piste et les vitesses de Squawk ;
   - `mendeleev_test.py` : la disposition du tableau périodique et les masses molaires de
     composés courants ;
   - `liftoff_test.py` : chaque courbe de poussée contre son impulsion certifiée, les apogées
     contre une intégration de Runge-Kutta ;
   - `slingshot_test.py` : chaque niveau de Slingshot se gagne, et son par est la plus petite
     puissance qui gagne ;
   - `thermal_test.py` : la compensation du BMP280 et le modèle du capteur, l'altitude et le
     filtre de Kalman de Thermal ;
   - `richter_test.py` : les tranches d'intensité de l'échelle ShakeMap, le détecteur STA/LTA
     sur du bruit et sur un séisme synthétique ;
   - `rs41_test.py` : le décodeur RS41 de Sonde Hunter sur des trames encodées d'après le
     format publié, avec gigue, bruit et erreurs de bits, et l'encodeur de l'émulateur ;
   - `tide_test.py` : les marées de Marlin dans les 73 ports européens face à
     `tools/tide_model.py`, les tables de marée de la carte SD sous leurs différentes formes,
     et une table exportée en XLSX par `tools/tides.py` puis reconvertie ;
3. un **test de fumée** de chaque app : 800 appuis au hasard en natif, trois graines, avec
   AddressSanitizer et UBSan, le matériel simulé débranché puis rebranché en cours de route ;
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
| `sdk/` | Les en-têtes du SDK qu'une app inclut (`furi.h`, `furi_hal_gpio.h`, `furi_hal_i2c.h`, `furi_hal_subghz.h`, `gui/…`, `notification/…`, `storage/storage.h`…), mêmes noms et signatures |
| `runtime/` | Le runtime : `sched.c` threads, `sync.c` files et mutex, `timer.c`, `string.c`, `hal.c`, `canvas.c`, `elements.c`, `gui.c` (services GUI et entrées), `view.c`, `modules/`, `notification.c`, `storage.c`, `dialogs.c`, `app.c` |
| `runtime/hw.c` | Le matériel : GPIO et callbacks d'interruption, bus I2C externe, sortie 5 V, récepteur Sub-GHz, vérifications à la fin de l'app |
| `runtime/serial.c` | Les ports série, avec le Deck sur l'USART |
| `runtime/sim*.c` | Les appareils simulés : `sim.c` (paramètres, calculs et nombres aléatoires, scénario du vario), `sim_bmp280.c`, `sim_mpu6050.c`, `sim_rs41.c`, `sim_deck.c` |
| `runtime/host.h` | La frontière entre le runtime et son hôte (navigateur ou natif) |
| `web/runtime.js` | Hôte du navigateur : ordonnancement Asyncify, carte SD, imports ; tourne aussi sous Node |
| `web/index.html` | La page |
| `native/run.c` | Hôte natif : coroutines, horloge virtuelle, script de touches (avec les étapes `sim:`), PNG |
| `examples/` | Apps d'exemple |
| `tests/` | `wasm_run.js` (exécution WebAssembly sans écran), les `*_test.py` et leurs pilotes `*_driver.c` |
| `screens.py` | Les captures de `docs/screens/` |
| `third_party/u8g2/` | u8g2 2.35.30 (BSD 2 clauses), réduit aux fichiers et aux cinq polices utiles |

`runtime.js` peut piloter une app dans une autre page :

```js
const sd = new FlipEmu.SDCard("ma-cle-de-stockage");      // ou null : en mémoire seulement
const app = await FlipEmu.FlipperApp.load(wasmBytes, {
  sd, onFrame: (fb) => draw(fb),                           // 1024 octets, 8 pages de 128 colonnes
  onLog: (level, text) => console.log(level, text), onTone, onLed, onVibro, onBacklight, onExit, onCrash,
});
requestAnimationFrame(function loop(t) { app.step(16); requestAnimationFrame(loop); });
app.key(FlipEmu.Key.Ok, true); app.key(FlipEmu.Key.Ok, false);

app.simParams();     // matériel simulé : [{key, label, unit, group, min, max, step, ro, value}, …]
app.sim("cpm", 500); // règle un paramètre (false si la clé est inconnue)
app.simUsed();       // ce que l'app a touché, en bits : 1 I2C, 2 interruptions GPIO, 4 sortie 5 V, 8 Sub-GHz
```

L'émulateur est sous licence MIT comme le reste de Flipverse. Le runtime a été écrit pour
l'émulateur d'après le comportement documenté du SDK ; il ne contient pas de code du firmware.
