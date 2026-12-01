/*
 * Flipverse - src/app.h
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#pragma once

/*
 * Flipverse - src/app.h
 * Utilise par : toutes les apps (moteur commun)
 *
 * En-tete unique du projet : modes, etat de chaque ecran (union App.s), menus,
 * modules et prototypes de tous les fichiers.
 *
 * Organisation du code (le detail est dans README.md, section Developpement) :
 *   main.c      glue Flipper : GUI, timer, son, LED, vibreur, carte SD, reglages
 *   core.c      moteur de menu et aiguillage des modes
 *   gfx.c       helpers de dessin (theme, gros texte, sprites, tramage, mini terminal)
 *   zones.c     fuseaux horaires, calendrier, villes
 *   app_*.c     point d'entree, menus et modules de chacune des sept apps
 *   props.c     accessoires de film (terminal, access, compte a rebours, download)
 *   boot.c      simulateur de demarrage de vieilles machines
 *   radio.c     stations ondes courtes (recepteur simule, decodeur, horaires, fiches)
 *   savers.c    ecrans de veille retro (etoiles, pluie, tuyaux, labyrinthe, disquettes)
 *   demo.c      ecrans de veille demoscene (logo, vie, feu, tunnel, plasma, Lissajous)
 *   ships.c     ecrans de veille spatiaux (fusee, hyperespace, vaisseau, amarrage)
 *   clocks.c    horloges et outils (binaire, Nixie, palettes, chrono, Pomodoro, calendrier)
 *   sky.c       lune et soleil (phase de lune, lever, coucher, golden hour)
 *   sat.c       calculs orbitaux (TLE, SGP4, passages)
 *   space.c     traceur de satellites et globe
 *   astro.c     planetes, heure de Mars, Voyager
 *   worldmap.c  masques terre / mer
 *   docking.c   jeu d'amarrage (Space Shuttle)
 *   marine.c    marees, profondeur, cap et distance (Marlin)
 *   tools.c     outils : formulaires, formats, series E, reglages tools.bin
 *   onset.c     clap, timelapse, filtre ND, profondeur de champ (Flippywood)
 *   bench.c     resistances, LED, pont diviseur, NE555, bases (Ohm Sweet Ohm)
 *   celestial.c positions du ciel : temps sideral, precession, Soleil, corrections (Sextant)
 *   sextant.c   etoiles, meridienne, horloge astro, etoiles filantes (Sextant)
 *   nav.c       cap a suivre, vitesse-temps-distance, feux, mouillage, Beaufort (Marlin)
 *   moon.c      Lune et Soleil precis, nouvelles et pleines lunes, eclipses (Space Shuttle)
 *   eclipse.c   ecrans Eclipses et Moon tracker (Space Shuttle)
 *   orbit.c     Orbit lab : orbite, transfert de Hohmann, equation de la fusee (Space Shuttle)
 *   help.c      ecrans d'aide : texte replie et defilant, ouvert depuis le menu
 *   help_*.c    textes d'aide de chaque app (help_none.c pour les apps qui n'en ont pas)
 *   deck.c      grand ecran : lien serie avec le boitier Flipverse Deck (deck.h, deck_proto.h)
 *   hw.c        materiel du port GPIO : I2C, sortie 5 V, pause du service Expansion
 */

#include <furi.h>
#include <gui/canvas.h>
#include <input/input.h>

#define HH_W       128
#define HH_H       64
#define HH_TICK_MS 50 // 20 images par seconde

typedef enum {
    ModeMenu,
    // Accessoires de film
    ModeTerminal,
    ModeGranted,
    ModeDenied,
    ModeCountdown,
    ModeDownload,
    // Simulateur de boot
    ModeBootBios,
    ModeBootDos,
    ModeBoot8bit,
    ModeBootUnix,
    ModeBootDesktop,
    // Ecrans de veille (savers.c)
    ModeStars,
    ModeRain,
    ModePipes,
    ModeMaze,
    ModeFloppy,
    // Ecrans de veille (demo.c)
    ModeBounce,
    ModeLife,
    ModeFire,
    ModeTunnel,
    ModePlasma,
    ModeLissajous,
    // Horloges et outils (clocks.c)
    ModeBinary,
    ModeNixie,
    ModeFlip,
    ModeAnalog,
    ModeStopwatch,
    ModePomodoro,
    ModeCalendar,
    ModeMoon,
    ModeSun,
    // Radio (radio.c) : une entree par categorie de stations
    ModeRadioAll,
    ModeRadioMarkers,
    ModeRadioNumbers,
    ModeRadioTime,
    ModeRadioUtility,
    ModeRadioLegends,
    // Espace (space.c)
    ModeSatTracker,
    ModeGlobe,
    ModePlanets,
    ModeMars,
    ModeVoyager,
    // Ecrans de veille spatiaux (ships.c)
    ModeLaunch,
    ModeHyperspace,
    ModeStarship,
    ModeDocking,
    // Jeu d'amarrage (docking.c)
    ModeDockEasy,
    ModeDockNormal,
    ModeDockHard,
    // Outils marins (marine.c)
    ModeTideTable,
    ModeTideCurve,
    ModeTideSprings,
    ModeCourse,
    ModeDepth,
    ModeTidePort,
    // Boite a outils : tournage et photo (onset.c)
    ModeSlate,
    ModeTimelapse,
    ModeNdFilter,
    ModeDof,
    // Boite a outils : electronique (bench.c)
    ModeResistor,
    ModeLedResistor,
    ModeDivider,
    Mode555,
    ModeBases,
    // Ciel et navigation astronomique (sextant.c)
    ModeStarFinder,
    ModeNoonSight,
    ModeAstroClock,
    ModeMeteors,
    // Outils de navigation (nav.c)
    ModeCourseToSteer,
    ModeSpeedTime,
    ModeLights,
    ModeAnchor,
    ModeBeaufort,
    // Space Shuttle : eclipses et Lune (eclipse.c), Orbit lab (orbit.c)
    ModeEclipses,
    ModeMoonTrack,
    ModeOrbit,
    ModeHohmann,
    ModeRocket,
    // Squawk : calculateur de vol et reference (squawk.c)
    ModeWindTri,
    ModeCrosswind,
    ModeAirspeed,
    ModeFuel,
    ModeAtmos,
    ModeIcao,
    ModeTransponder,
    ModeLightGun,
    // Mendeleev : tableau periodique et chimie (mendeleev.c)
    ModeElements,
    ModeMolar,
    ModeConstants,
    ModeUnits,
    // Liftoff : fusees modeles reduits (liftoff.c)
    ModeMotors,
    ModeApogee,
    ModeChute,
    ModeRangeSafety,
    ModeLaunchCount,
    // Touchdown : jeu d'atterrissage (touchdown.c)
    ModeLandCalm,
    ModeLandCrosswind,
    ModeLandGusty,
    ModeLandShort,
    // Slingshot : jeu d'assistance gravitationnelle (slingshot.c)
    ModeSlingshot,
    // Thermal : variometre avec un BMP280 (thermal.c)
    ModeVario,
    ModeVarioGraph,
    ModeVarioLog,
    ModeVarioSetup,
    ModeVarioWiring,
    // Richter : sismographe avec un MPU6050 (richter.c)
    ModeSeismo,
    ModeQuakeDetect,
    ModeQuakeLog,
    ModeLevel,
    ModeAccelWiring,
    // Becquerel : compteur Geiger sur le GPIO (becquerel.c)
    ModeGeiger,
    ModeGeigerHistory,
    ModeGeigerDose,
    ModeGeigerTube,
    ModeGeigerWiring,
    // Uplink : satellites radioamateurs (uplink.c)
    ModeUplinkSats,
    ModeUplinkLive,
    ModeUplinkPasses,
    ModeUplinkFreqs,
    // Sonde Hunter : ballons-sondes RS41 (sonde.c)
    ModeSondeRx,
    ModeSondeTrack,
    ModeSondeData,
    ModeSondeLanding,
    ModeSondeSetup,
    // Aide (help.c)
    ModeHelp,
} Mode;

// MenuItem.value et HelpTopic.value tiennent sur un octet
_Static_assert(ModeHelp < 256, "too many modes for MenuItem.value");

#define HH_MENU_PAGES 7 // pages de menu par app, au plus

typedef enum {
    HhLedOff,
    HhLedRed,
    HhLedGreen,
    HhLedWhite,
} HhLed;

/* ---------- Mini terminal texte (21 colonnes x 6 lignes) ---------- */

#define TERM_COLS 21
#define TERM_ROWS 6

typedef struct {
    char line[TERM_ROWS][TERM_COLS + 1];
    uint8_t row;
    uint8_t col;
} Term;

/* ---------- Etat de chaque mode ---------- */

/* moon.c : Lune et Soleil precis, eclipses (sans affichage) */
typedef struct {
    float ra, dec; // degres, equateur et equinoxe de la date (apparents)
    float lon, lat; // ecliptiques de la date, degres
    float dist_km;
} CelBody;

typedef enum {
    EclipseNone,
    EclipsePenumbral,
    EclipsePartial,
    EclipseAnnular,
    EclipseTotal,
    EclipseHybrid,
} EclipseType;

typedef enum {
    EclipseLocalOutside, // pas d'eclipse a cet endroit (solaire)
    EclipseLocalBelow, // l'astre est sous l'horizon pendant l'eclipse
    EclipseLocalPartly, // il se leve ou se couche pendant l'eclipse
    EclipseLocalVisible,
} EclipseLocal;

typedef struct {
    int32_t t_max; // maximum, UTC (solaire : plus courte distance de l'axe de l'ombre a la Terre)
    int32_t local_max; // maximum vu de la Home zone
    int32_t c[6]; // lunaire : P1 U1 U2 U3 U4 P4 ; solaire, vu du lieu : debut, totalite, fin totalite, fin
    int16_t mag1000; // grandeur x 1000 (lunaire : ombrale, ou penombrale si penombrale)
    int16_t gamma1000; // distance de l'axe au centre de la Terre, rayons terrestres x 1000
    int16_t local_mag1000;
    int16_t obscuration1000; // part du Soleil cachee vue du lieu
    int16_t where_lat, where_lon; // centiemes de degre : plus grande eclipse, ou Lune au zenith
    int8_t alt_max; // hauteur de l'astre au maximum vu du lieu, degres
    uint8_t solar;
    uint8_t type; // EclipseType
    uint8_t local; // EclipseLocal
    uint8_t local_type; // type vu du lieu
} Eclipse;

/* Eclipses (eclipse.c) : la liste se remplit quelques lunaisons par tick */
#define ECLIPSE_MAX 16

typedef struct {
    Eclipse list[ECLIPSE_MAX];
    uint8_t count;
    uint8_t sel, top;
    bool detail;
    bool done;
    uint8_t zone; // Home zone des circonstances locales
    int32_t next; // prochaine syzygie a examiner
    bool next_full; // elle est une pleine lune
    uint16_t checked; // syzygies examinees
} EclipseState;

/* Moon tracker (eclipse.c) */
#define MOON_SAMPLES 97 // hauteur toutes les 15 minutes, de 0 h a 24 h

typedef struct {
    int16_t day_offset;
    uint8_t view; // 0 ciel du jour, 1 distance
    bool valid;
    int32_t day_start; // 0 h locale du jour affiche (UTC)
    int8_t alt[MOON_SAMPLES];
    int32_t rise, set, transit; // 0 : pas ce jour-la
    int8_t transit_alt;
    int32_t perigee, apogee, next_full;
    float perigee_km, apogee_km, full_km;
    bool orbit_valid;
} MoonTrackState;

/* Squawk (squawk.c) */
typedef struct {
    uint8_t field;
    uint8_t view;
    uint8_t play; // morse : element joue + 1 (0 : silence)
    uint8_t wait; // ticks restants de cet element
    uint16_t ident; // ticks restants de l'IDENT du transpondeur
} SquawkState;

/* Mendeleev (mendeleev.c) */
#define MOLAR_SLOTS 6

typedef struct {
    uint8_t field;
    uint8_t view; // tableau : 0 tableau, 1 fiche ; masse molaire : 0 formule, 1 choix d'un element
    uint8_t top; // premiere ligne visible d'une liste
    uint8_t pick; // element sous le curseur du tableau (0..117)
} ChemState;

/* Liftoff (rocket.c, liftoff.c) */
#define MOTOR_CURVE  16
#define ROCKET_TRACE 200 // altitude toutes les 0,1 s : 20 s

typedef struct {
    char name[6];
    const char* maker;
    uint8_t diameter_mm;
    float impulse; // N.s
    float avg_thrust; // N
    float burn_s; // duree certifiee
    float total_g, prop_g;
    const char* delays; // "0,3,5,7"
    float curve_s; // duree de la courbe
    uint16_t curve[MOTOR_CURVE]; // dixiemes de newton
} Motor;

typedef struct {
    float dry_g; // fusee sans moteur
    float diam_mm;
    float cd;
    float rod_m;
} RocketSpec;

typedef struct {
    bool ok;
    float apogee_m, apogee_s;
    float max_speed, max_accel_g;
    float burnout_alt, burnout_speed;
    float rod_speed;
    float thrust_weight;
    uint8_t trace_n;
    int16_t trace[ROCKET_TRACE]; // m
} RocketFlight;

typedef struct {
    const char* name;
    float min_ns, max_ns;
    uint16_t site_ft; // plus petit cote du terrain
    uint8_t distance_ft, complex_ft; // distance des spectateurs (fusee simple, complexe)
} RocketClass;

typedef struct {
    uint8_t field;
    uint8_t view;
    bool valid; // flight calcule pour les reglages actuels
    RocketFlight flight;
    // Compte a rebours
    bool running, done;
    uint32_t start;
    int8_t last_second;
} LiftoffState;

/* Touchdown (touchdown.c) */
typedef struct {
    uint8_t phase; // 0 briefing, 1 en vol, 2 resultat
    bool keys[5]; // touches tenues : haut, bas, droite, gauche, OK
    float x, y, h; // m : le long de la piste (0 au seuil), a droite de l'axe, hauteur
    float v; // m/s, vitesse air
    float gamma, gamma_cmd; // pente, degres (negatif : descente)
    float heading; // degres par rapport a l'axe de piste
    float bank; // degres
    float wind_x, wind_y; // vent, m/s (wind_y : vers la droite)
    float gust;
    bool flare; // sous 30 ft : les fleches deviennent le palonnier
    bool power_idle;
    uint32_t t;
    // Resultat
    int16_t score;
    int16_t vs_fpm;
    int16_t touch_x, touch_y;
    int8_t touch_heading;
    uint8_t reason; // 0 pose, sinon cause de l'accident
    uint16_t seed;
} LandState;

/* Slingshot (slingshot.c) */
#define SLING_TRAIL   96
#define SLING_MAX_TICKS 300 // 15 s de vol au plus
#define SLING_PREVIEW 48

typedef struct {
    uint8_t level;
    uint8_t phase; // 0 choix du niveau, 1 visee, 2 vol, 3 gagne, 4 perdu
    float angle; // degres, 0 vers la droite, sens horaire a l'ecran
    uint8_t power; // 1..30
    uint8_t boosts; // poussees restantes en vol
    float px, py, vx, vy;
    uint32_t t; // ticks depuis le debut du niveau (planetes en mouvement)
    uint32_t flight_t;
    uint8_t fuel; // carburant depense
    uint8_t stars;
    uint8_t reason;
    uint8_t trail_n, trail_head;
    int8_t trail_x[SLING_TRAIL], trail_y[SLING_TRAIL];
    uint8_t preview_n;
    int8_t preview_x[SLING_PREVIEW], preview_y[SLING_PREVIEW];
} SlingState;

/* Ecrans des apps a capteur (thermal.c, richter.c...) : le materiel vit hors de cet etat */
typedef struct {
    uint8_t field;
    uint8_t view;
    uint8_t sel, top;
    uint32_t t0;
} SensorScreenState;

/* Aide : un sujet par ecran, par page de menu, plus le guide de l'app (help_*.c) */
typedef enum {
    HelpMode, // explique le mode `value`
    HelpPage, // explique la page de menu `value`
    HelpGuide, // guide general de l'app
} HelpKind;

typedef struct {
    uint8_t kind;
    uint8_t value;
    const char* title;
    const char* text; // '\n' : nouvelle ligne ; ligne qui commence par '#' : intertitre
} HelpTopic;

#define HELP_MAX_LINES 120

typedef struct {
    const HelpTopic* topic;
    uint16_t start[HELP_MAX_LINES];
    uint8_t len[HELP_MAX_LINES];
    uint8_t heading[HELP_MAX_LINES / 8];
    uint8_t lines;
    uint8_t top;
    bool wrapped;
} HelpState;

typedef struct {
    const char* text;
    uint8_t pos;
    uint8_t wait;
    uint8_t speed;
    uint8_t last;
    uint8_t custom_idx;
    bool manual;
    char buf[TERM_COLS + 1];
} TerminalState;

typedef struct {
    bool granted;
    uint8_t phase;
    uint8_t progress;
    uint16_t id_a;
    uint16_t id_b;
} AccessState;

typedef struct {
    int32_t remaining_ms;
    int32_t last_slot;
    uint32_t last;
    bool started;
    bool running;
    bool done;
    bool led;
} CountdownState;

typedef struct {
    uint16_t permille;
    uint16_t speed;
    uint8_t stall;
    uint8_t file;
    bool done;
} DownloadState;

typedef struct {
    uint8_t op;
    uint16_t arg;
    const char* text;
} BootStep;

typedef struct {
    const BootStep* script;
    uint8_t step;
    uint8_t pos;
    uint16_t wait;
    uint16_t mem;
} BootState;

#define STARS_COUNT 48
typedef struct {
    int16_t x[STARS_COUNT];
    int16_t y[STARS_COUNT];
    int16_t z[STARS_COUNT];
    uint8_t speed;
} StarsState;

#define RAIN_COLS 25
#define RAIN_ROWS 8
typedef struct {
    char grid[RAIN_ROWS][RAIN_COLS];
    int8_t head[RAIN_COLS];
    uint8_t len[RAIN_COLS];
    uint8_t div[RAIN_COLS];
} RainState;

#define PIPES_W 32
#define PIPES_H 16
typedef struct {
    uint8_t cell[PIPES_H][PIPES_W];
    int8_t x;
    int8_t y;
    uint8_t dir;
    uint16_t filled;
    uint8_t pause;
} PipesState;

#define MAZE_SIZE 8
typedef struct {
    uint8_t walls[MAZE_SIZE][MAZE_SIZE];
    uint8_t x;
    uint8_t y;
    uint8_t dir;
    bool turned;
    uint16_t steps;
} MazeState;

#define FLOPPY_COUNT 6
typedef struct {
    int16_t x[FLOPPY_COUNT]; // en quarts de pixel
    int16_t y[FLOPPY_COUNT];
    uint8_t speed[FLOPPY_COUNT];
} FloppyState;

/* ---------- demo.c ---------- */

#define LIFE_W 64 // cellules de 2 x 2 pixels
#define LIFE_H 32
#define FIRE_W 64
#define FIRE_H 34 // 2 lignes cachees en bas : le foyer

typedef struct {
    int16_t x;
    int16_t y;
    int8_t dx;
    int8_t dy;
    uint8_t style;
    uint8_t party; // celebration apres un coin parfait
    uint16_t corners;
} BounceState;

typedef struct {
    uint8_t cells[2][LIFE_H][LIFE_W / 8];
    uint8_t cur;
    uint16_t gen;
    uint16_t stale;
    uint32_t hashes[4];
} LifeState;

typedef struct {
    uint8_t a;
    uint8_t b;
    uint8_t phase;
    uint8_t shape;
} LissajousState;

typedef struct {
    uint8_t fb[HH_H][HH_W / 8]; // image 1 bit, format XBM
    uint8_t level; // reglage Haut / Bas (hauteur du feu, vitesse...)
    union {
        BounceState bounce;
        LifeState life;
        uint8_t heat[FIRE_H][FIRE_W];
        struct {
            uint8_t angle[HH_H / 2][HH_W / 2];
            uint8_t depth[HH_H / 2][HH_W / 2];
        } tunnel;
        uint8_t radius[HH_H / 2][HH_W / 2]; // plasma
        LissajousState lissajous;
    } u;
} DemoState;

/* ---------- clocks.c ---------- */

typedef struct {
    uint8_t hour;
    uint8_t minute;
    uint8_t old_hour;
    uint8_t old_minute;
    uint8_t anim_hour; // > 0 : la palette des heures tourne
    uint8_t anim_minute;
    bool ready;
} FlipState;

typedef struct {
    int16_t day_offset; // jours ou mois d'ecart avec aujourd'hui
    uint8_t zone; // ville (ecran soleil)
} DateViewState;

/* ---------- radio.c ---------- */

#define RADIO_QUEUE 64
#define RADIO_WF_H  14 // hauteur du waterfall

typedef struct {
    uint16_t freq; // Hz, ou une des valeurs speciales de radio.c (voix, donnees...)
    uint8_t vol; // 0..100
    uint8_t ticks;
    char ch; // caractere a ecrire dans le decodeur au debut de l'evenement
    const char* text; // ou chaine a ecrire
} RadioEvent;

typedef struct {
    uint8_t list[40]; // stations de la categorie choisie
    uint8_t count;
    uint8_t pos;
    uint8_t view; // 0 recepteur, 1 decodeur, 2 horaires, 3 fiche
    uint8_t scroll;
    uint8_t scroll_max; // calcule a l'affichage de la page
    bool muted;

    uint8_t tuning; // > 0 : animation de changement de frequence
    uint32_t vfo_from;
    uint32_t vfo; // frequence affichee, en centiemes de kHz

    RadioEvent queue[RADIO_QUEUE];
    uint8_t q_head;
    uint8_t q_len;
    RadioEvent cur;
    uint8_t cur_left;
    uint16_t phase;
    uint16_t step;

    // Sortie du tick courant (pour le son et l'affichage)
    uint16_t out_freq;
    uint8_t out_vol;
    uint8_t out_kind;
    uint8_t smeter; // 0..60

    // Temps reel (signaux horaires, balises)
    uint8_t last_sec;
    uint8_t sec_ticks;
    int32_t code_minute;
    uint8_t bits[60];
    int8_t slot;
    uint8_t timeline[200];

    uint8_t env[HH_W];
    uint8_t wf[RADIO_WF_H][HH_W / 8];
} RadioState;

/* ---------- Espace : calculs orbitaux (sat.c) ---------- */

// Le firmware compile avec -fsingle-precision-constant : une constante comme 2405522.0028779
// deviendrait un float (2405522.0). D(...) la garde en double (suffixe L).
#define D(x) ((double)(x##L))

typedef struct {
    float x, y, z;
} Vec3;

typedef struct {
    char name[25];
    uint32_t catnum;
    uint32_t revnum; // numero d'orbite a l'epoque du TLE
    double epoch_jd;
    double bstar, incl, node, ecc, argp, mo, no_kozai;
    // Constantes SGP4 calculees par sat_init
    bool ok;
    bool isimp;
    double no, a0, xke, mdot, argpdot, nodedot, omgcof, xmcof, nodecf, t2cof, xlcof, aycof;
    double delmo, sinmao, x7thm1, con41, x1mth2, cc1, cc4, cc5, eta;
    double d2, d3, d4, t3cof, t4cof, t5cof;
} Satellite;

typedef struct {
    float lat, lon; // radians
    Vec3 ecef; // km
} Observer;

typedef struct {
    Vec3 ecef;
    float lat, lon, alt; // radians, km
    float az, el, range; // vu de l'observateur : radians, km
    float speed; // km/s
    float sun_el; // elevation du Soleil chez l'observateur (radians)
    bool sunlit; // satellite eclaire par le Soleil
} SatView;

#define PASS_MAX 8

typedef struct {
    int32_t aos, tmax, los; // secondes UTC depuis 1970
    int32_t vis_start, vis_end;
    uint16_t az_aos, az_los; // degres
    int8_t max_el; // degres
    bool visible; // visible a l'oeil nu
} Pass;

typedef struct {
    int32_t t, end;
    float prev_el;
    bool running;
    bool in_pass;
    uint8_t count;
    Pass passes[PASS_MAX];
} PassSearch;

/* ---------- Espace : etats des ecrans ---------- */

#define SAT_USER_MAX 5
#define TRACK_N 141 // trace au sol : de -45 a +95 min, une minute par point
#define SKY_N 33

typedef struct {
    char user[SAT_USER_MAX][3][72]; // TLE du fichier tle.txt : nom, ligne 1, ligne 2
    uint8_t user_count;
    uint8_t count; // satellites integres + fichier
    uint8_t index;
    Satellite sat;
    bool sat_ok;
    Observer obs;
    uint8_t view; // 0 carte, 1 donnees, 2 passages, 3 ciel, 4 globe
    uint8_t pass_sel;
    PassSearch search;
    SatView now;
    int32_t now_t;
    int32_t track_t; // instant de calcul de la trace
    int16_t track_lat[TRACK_N]; // centiemes de degre
    int16_t track_lon[TRACK_N];
    uint8_t track_lit[(TRACK_N + 7) / 8];
    int8_t sky_el[SKY_N];
    uint16_t sky_az[SKY_N];
    uint8_t sky_for; // passage dont le trace du ciel est calcule (0xFF : aucun)
    bool zoom;
    bool alerted;
    float spin; // globe : rotation en mode ecran de veille
} TrackerState;

typedef struct {
    uint8_t view; // planetes : 0 systeme solaire, 1 ciel de ce soir
    bool outer;
    int32_t offset_days; // deplacement dans le temps
    int8_t hold; // jours ajoutes a chaque tick tant qu'une fleche est maintenue
    uint8_t which; // Voyager 1 ou 2
    uint8_t last_sec;
    uint8_t sub_ticks; // ticks depuis le debut de la seconde
} AstroState;

typedef struct {
    int16_t x, y; // 1/16 de pixel
    int16_t vx, vy;
    uint8_t life;
    uint8_t kind;
} Particle;

#define FX_PARTICLES 56
#define FX_STARS 48

typedef struct {
    uint32_t t; // ticks dans la phase
    uint8_t phase;
    uint8_t variant;
    Particle p[FX_PARTICLES];
    int16_t sx[FX_STARS], sy[FX_STARS], sz[FX_STARS];
    float ax, ay, az; // angles du vaisseau 3D
    int32_t value;
    int32_t value2;
} ShipsState;

// Jeu d'amarrage : 6 degres de liberte, physique newtonienne (une impulsion = un peu de vitesse)
typedef struct {
    float range, y, z; // m : distance au port, ecart lateral (droite +), vertical (haut +)
    float vr, vy, vz; // m/s : vitesse d'approche (+ = on se rapproche), laterale, verticale
    float roll, pitch, yaw; // degres d'erreur d'orientation
    float wr, wp, wy; // degres par seconde
    uint8_t ctl; // 0 translation, 1 rotation, 2 avance / roulis
    uint8_t level;
    uint8_t result; // 0 en vol, 1 amarre, 2 echec
    uint32_t ticks;
    uint16_t pulses; // impulsions tirees
    int16_t fuel; // impulsions restantes (-1 : illimite)
    uint16_t score;
    char reason[28];
    uint8_t puff_dir, puff_t; // jet de propulseur a afficher
    int16_t star_x[24], star_y[24];
} DockGame;

// Marees (marine.c) : resultats mis en cache pour le port et le jour affiches
#define TIDE_SAMPLES 241 // une valeur toutes les 6 minutes sur 24 h
#define TIDE_EVENTS 6
#define TIDE_DAYS 16
#define TIDE_NO_HEIGHT INT16_MIN

typedef struct {
    int32_t day; // jour local affiche (jours depuis 1970)
    uint8_t port;
    bool valid;
    int16_t curve[TIDE_SAMPLES]; // cm : TAW (ports belges), niveau moyen (europeens), table
    uint8_t event_count;
    int16_t event_min[TIDE_EVENTS]; // minute locale dans la journee
    int16_t event_cm[TIDE_EVENTS]; // TIDE_NO_HEIGHT : heure seule
    bool event_high[TIDE_EVENTS];
    int16_t cursor; // minute locale (courbe)
    bool follow_now;
    // Vives-eaux / mortes-eaux : marnage de chacun des 16 prochains jours
    uint8_t range_done;
    int16_t range_cm[TIDE_DAYS + 4]; // [2] = aujourd'hui
    int32_t range_from;
    uint8_t field; // calcul de profondeur : champ selectionne
    // Choix du port : liste des regions (level 0) ou des ports d'une region (level 1)
    uint8_t pick_level, pick_region, pick_pos, pick_top;
} TideState;

/* ---------- Fuseaux horaires ---------- */

#define ZONE_COUNT 12
#define ZONE_LONDON 4
#define ZONE_BRUSSELS 5

typedef struct {
    const char* code; // 3 lettres, pour la vue monde
    const char* name;
    int16_t offset_min; // decalage UTC en heure d'hiver
    uint8_t dst; // regle de changement d'heure
    int16_t lat; // latitude en centiemes de degre (nord positif)
    int16_t lon; // longitude en centiemes de degre (est positif)
} Zone;

typedef struct {
    uint8_t hour;
    uint8_t minute;
    int8_t day_delta; // -1 = la veille, +1 = le lendemain (par rapport a l'heure locale)
    int16_t offset_min; // decalage UTC du moment, heure d'ete comprise
} ZoneTime;

/* ---------- Etat global ---------- */

#define HH_CUSTOM_MAX 32

/* ---------- Outils (tools.c, onset.c, bench.c) ---------- */

// Etat d'un ecran d'outil, remis a zero a chaque entree
typedef struct {
    uint8_t field; // champ selectionne
    uint8_t last_second; // clap : seconde de l'horloge au tick precedent
    uint32_t second_tick; // clap : tick ou cette seconde a commence
    uint8_t clap; // clap : ticks restants d'affichage du clap
    char clap_tc[16]; // clap : timecode fige au moment du clap
    bool running; // minuteur (timelapse, pose longue) ou ecoute (NE555)
    uint32_t start; // tick de depart du minuteur
    uint16_t shots; // timelapse : photos deja signalees
    uint8_t flash; // ticks restants d'un eclair (LED, ecran)
    uint8_t beeped; // pose longue : dernier bip de compte a rebours
    uint8_t view; // vue de l'ecran (liste / carte...)
    uint8_t top; // premiere ligne visible d'une liste
} ToolState;

// Choix des outils, gardes d'un lancement a l'autre (tools.bin)
typedef struct {
    uint16_t roll, scene, take; // clap
    uint8_t fps; // clap : index dans la liste des cadences
    uint8_t tl_event, tl_clip, tl_fps; // timelapse
    uint8_t nd_shutter, nd_stops; // filtre ND
    uint8_t dof_sensor, dof_focal, dof_aperture, dof_distance; // profondeur de champ
    uint8_t res_band[5]; // code couleur : couleur de chaque bague
    uint8_t res_five; // 1 = 5 bagues
    uint8_t led_supply, led_color, led_current, led_count; // resistance de LED
    uint8_t div_vin; // pont diviseur : tension d'entree (index)
    uint16_t div_vout; // pont diviseur : tension de sortie voulue (dixiemes de V)
    uint8_t t555_r1, t555_r2, t555_c; // NE555 astable
    uint16_t base_value; // bases
    uint8_t base_wide; // 1 = 16 bits
    uint8_t base_bit; // bit sous le curseur
    // Meridienne (Sextant) : hauteur lue au sextant, erreur d'index, hauteur d'oeil
    uint8_t noon_deg; // degres
    uint16_t noon_min10; // dixiemes de minute d'arc
    int16_t noon_ic10; // correction d'index, dixiemes de minute (signee)
    uint8_t noon_eye2; // hauteur d'oeil, demi-metres
    uint8_t noon_north; // 1 = Soleil au nord de l'observateur
    // Navigation (Marlin)
    uint16_t cts_track; // route fond voulue, degres
    uint16_t cts_speed10; // vitesse surface, dixiemes de noeud
    uint16_t cts_set; // direction du courant (vers ou il porte), degres
    uint8_t cts_drift10; // vitesse du courant, dixiemes de noeud
    uint16_t cts_dist10; // distance a parcourir, dixiemes de mille
    uint16_t std_speed10, std_dist10, std_time_min; // vitesse, distance, temps
    uint8_t std_solve; // grandeur calculee : 0 temps, 1 distance, 2 vitesse
    uint8_t light_eye2; // hauteur d'oeil, demi-metres
    uint16_t light_height; // hauteur du feu, metres
    uint8_t light_nominal; // portee nominale, milles
    uint16_t anchor_depth10; // profondeur au mouillage, dixiemes de metre
    uint8_t anchor_rise10; // marnage a venir, dixiemes de metre
    uint8_t anchor_free10; // franc-bord a l'etrave, dixiemes de metre
    uint8_t anchor_ratio; // index du rapport de touage
    uint8_t anchor_boat; // longueur du bateau, metres
    uint8_t beaufort_kn; // vent, noeuds
    // Orbit lab (Space Shuttle) ; tools.bin plus ancien : ces champs gardent leurs valeurs par defaut
    uint8_t orbit_body; // 0 Terre, 1 Lune, 2 Mars
    uint16_t orbit_alt; // km
    uint8_t hoh_body;
    uint16_t hoh_from, hoh_to; // km
    uint16_t rocket_isp; // s
    uint16_t rocket_full10, rocket_empty10; // dixiemes de tonne
} ToolboxSettings;

/* Reglages des apps arrivees apres la 0.9, chacun dans son fichier (prefs_open) ;
 * on n'ajoute des champs qu'a la fin */
typedef struct {
    uint16_t tc, tas, wdir, wspd, dist; // triangle du vent : route, vitesse vraie, vent, distance
    int8_t var; // declinaison magnetique, est positif
    uint8_t rwy; // vent de travers : piste 1..36
    uint16_t xw_dir;
    uint8_t xw_spd, xw_gust;
    int16_t elev; // vitesse vraie : altitude (ft), QNH, temperature, vitesse indiquee
    uint16_t qnh;
    int8_t oat;
    uint16_t ias;
    uint16_t fuel; // carburant : a bord, consommation (dixiemes par heure), reserve (min), vitesse sol
    uint16_t burn10;
    uint8_t reserve;
    uint16_t fuel_gs;
    uint8_t fuel_unit; // 0 litres, 1 gallons US
    uint16_t isa_alt100; // atmosphere : altitude en centaines de pieds
    uint16_t xpdr; // transpondeur : 4 chiffres octaux
    uint8_t letter; // alphabet : 0..35
    uint8_t light; // signal lumineux : 0..6
} SquawkPrefs;

typedef struct {
    uint8_t z; // tableau : element choisi (1..118)
    uint8_t slot_z[MOLAR_SLOTS]; // masse molaire : element de chaque case (0 : vide)
    uint8_t slot_n[MOLAR_SLOTS]; // et son nombre d'atomes
    uint8_t preset; // formule toute faite choisie
    uint16_t grams10; // masse a convertir en moles, dixiemes de gramme
    uint8_t unit_cat; // convertisseur : grandeur, unite de depart
    uint8_t unit_from;
    int16_t unit_value10; // valeur, dixiemes
    int8_t unit_exp; // puissance de 10 de la valeur
} ChemPrefs;

typedef struct {
    uint8_t motor; // index dans rocket_motors
    uint16_t dry_g; // fusee sans moteur
    uint8_t diam_mm;
    uint8_t cd100;
    uint8_t rod_dm; // longueur de la tige, decimetres
    uint8_t descent10; // parachute : vitesse de descente, dixiemes de m/s
    uint8_t chute_cd100;
    uint8_t safety_class;
    uint8_t count_s; // compte a rebours
} LiftoffPrefs;

typedef struct {
    uint16_t best[4]; // meilleur score de chaque niveau
    uint16_t landings;
} LandPrefs;

#define SLING_LEVELS 12

typedef struct {
    uint16_t qnh10; // dixiemes de hPa
    uint8_t climb_thr10; // bip de montee a partir de (dixiemes de m/s)
    uint8_t sink_thr10; // alarme de descente sous moins (dixiemes de m/s)
    uint8_t feet; // 1 : altitudes en pieds
    uint8_t quiet_menu; // reserve
} ThermalPrefs;

typedef struct {
    uint32_t freq_khz; // frequence d'ecoute
    uint8_t manual; // 1 : position saisie, 0 : la Home zone
    int32_t lat1000, lon1000; // position saisie, millidegres
    uint8_t burst_km; // altitude d'eclatement prevue
    uint8_t descent10; // vitesse de descente au sol sous parachute, dixiemes de m/s
    uint8_t hunt; // 1 : bips selon le signal
} SondePrefs;

typedef struct {
    uint8_t sel; // entree choisie dans la table des frequences
    uint8_t exact; // 1 : frequences au hertz, 0 : canal FM le plus proche (pas de 5 kHz)
} UplinkPrefs;

typedef struct {
    uint8_t tube; // index dans la liste des tubes
    uint16_t custom_cpm; // tube "Custom" : coups par minute pour 1 uSv/h
    uint16_t alarm100; // alarme au-dessus de (centiemes de uSv/h)
    uint8_t clicks; // 1 : un clic par coup
    uint8_t led; // 1 : un eclair de la LED par coup
} GeigerPrefs;

typedef struct {
    uint8_t threshold10; // declenchement STA/LTA (dixiemes)
    uint8_t axis; // trace : 0 X, 1 Y, 2 Z, 3 ensemble
    uint8_t alarm; // 1 : bip, LED et vibreur au declenchement
    uint8_t gain; // trace : 0 automatique, sinon pleine echelle 2^gain mg
} RichterPrefs;

typedef struct {
    uint8_t stars[SLING_LEVELS]; // etoiles gagnees (0 : pas reussi)
    uint8_t level; // dernier niveau joue
} SlingPrefs;

// Grand ecran (boitier Flipverse Deck, deck.c) : etat affiche dans le menu
typedef enum {
    DeckOff,
    DeckWaiting, // option active, boitier pas encore entendu
    DeckLinked,
    DeckBusy, // port serie utilise par autre chose
} DeckState;

typedef struct App {
    Mode mode;
    bool sound;
    bool dark;
    bool deck; // grand ecran demande (memorise)
    DeckState deck_state; // mis a jour par main.c
    uint32_t ticks; // ticks depuis l'entree dans le mode courant

    uint8_t menu_page;
    uint8_t menu_pos[HH_MENU_PAGES];
    uint8_t menu_top[HH_MENU_PAGES];

    uint16_t countdown_set_s;

    // Chronometre : continue de tourner quand on quitte l'ecran
    bool sw_running;
    uint32_t sw_start; // tick de depart du segment en cours
    uint32_t sw_accum_ms; // temps cumule des segments precedents
    uint32_t sw_lap_start_ms;
    uint32_t sw_laps[3]; // derniers tours, le plus recent en premier
    uint8_t sw_lap_count;

    // Pomodoro : continue aussi en arriere-plan, et sonne de n'importe quel ecran
    uint8_t pomo_phase; // 0 = concentration, 1 = pause courte, 2 = pause longue
    bool pomo_running;
    bool pomo_started;
    uint32_t pomo_end; // tick de fin (en cours)
    uint32_t pomo_left_ms; // temps restant (en pause)
    uint8_t pomo_done; // sessions de concentration terminees
    uint8_t pomo_focus_min;

    // Horloge binaire
    uint8_t zone_home; // ville ou se trouve le Flipper (son horloge est a cette heure)
    uint8_t zone_sel; // ville affichee
    bool world_view; // 4 villes a la fois

    Term term;

    union {
        TerminalState terminal;
        AccessState access;
        CountdownState countdown;
        DownloadState download;
        BootState boot;
        StarsState stars;
        RainState rain;
        PipesState pipes;
        MazeState maze;
        FloppyState floppy;
        DemoState demo;
        FlipState flip;
        DateViewState date;
        RadioState radio;
        TrackerState tracker;
        AstroState astro;
        ShipsState ships;
        DockGame dock;
        TideState tide;
        ToolState tool;
        HelpState help;
        EclipseState eclipse;
        MoonTrackState moontrack;
        SquawkState squawk;
        ChemState chem;
        LiftoffState liftoff;
        LandState land;
        SlingState sling;
        SensorScreenState sensor;
    } s;
    // Outils marins : choix gardes d'un ecran a l'autre
    uint8_t tide_port;
    bool tide_taw; // hauteurs par rapport au TAW au lieu du zero des cartes (LAT)
    uint8_t nav_from, nav_to, nav_speed;
    int8_t nav_var; // declinaison magnetique, degres (est positif)
    // Calcul de profondeur (cm) : tirant d'eau, sonde de la carte, pied de pilote
    int16_t draft_cm, chart_cm, margin_cm;
    bool marine_loaded;
    uint8_t marine_dirty; // ticks avant l'enregistrement des reglages marins
    uint16_t dock_best[3]; // meilleurs scores de la session
    // Outils de Flippywood et d'Ohm Sweet Ohm : choix memorises sur la carte SD
    ToolboxSettings tb;
    bool tb_loaded;
    uint8_t tb_dirty; // ticks avant l'enregistrement de tools.bin

    // Lignes perso du terminal, chargees depuis la carte SD (optionnel)
    char custom[HH_CUSTOM_MAX][TERM_COLS + 1];
    uint8_t custom_count;

    // Reglages des apps arrivees apres la 0.9 : un fichier par app (prefs_* dans tools.c)
    const char* cfg_file;
    uint32_t cfg_magic;
    uint16_t cfg_size;
    uint8_t cfg_dirty; // ticks avant l'enregistrement
    union {
        uint32_t none;
        SquawkPrefs squawk;
        ChemPrefs chem;
        LiftoffPrefs liftoff;
        LandPrefs land;
        SlingPrefs sling;
        ThermalPrefs thermal;
        RichterPrefs richter;
        GeigerPrefs geiger;
        UplinkPrefs uplink;
        SondePrefs sonde;
    } cfg;
} App;

/* ---------- Services fournis par main.c ---------- */

void hh_beep(App* app, float freq, uint32_t ms); // bip non bloquant
void hh_beep_stop(App* app);
void hh_led(App* app, HhLed led);
void hh_vibro(App* app);
void hh_tone(App* app, float freq, float volume); // son continu, a rappeler a chaque tick (0 = silence)
void hh_clock(uint8_t* hour, uint8_t* minute, uint8_t* second, uint16_t* year, uint8_t* month, uint8_t* day);
// Lit un fichier de apps_data/flippywood/ ; renvoie le nombre d'octets lus (0 si absent)
size_t hh_read_data_file(const char* name, char* buf, size_t size);
bool hh_write_data_file(const char* name, const void* buf, size_t size);
bool hh_append_data_file(const char* name, const void* buf, size_t size); // ajoute a la fin (journaux)
// Appelle line() pour chaque ligne du fichier (95 caracteres au plus, sans fin de ligne) ;
// line() renvoie false pour arreter. Renvoie false si le fichier n'existe pas.
bool hh_read_data_lines(const char* name, bool (*line)(const char* text, void* ctx), void* ctx);
bool hh_list_data_dir(const char* dir, bool (*file)(const char* name, void* ctx), void* ctx); // fichiers d'un sous-dossier
void hh_click(App* app); // clic de 1 ms (compteur Geiger), sans toucher a un son en cours

/* ---------- Menus et modules (decrits par app_flippywood.c, app_savers.c, app_space.c) ---------- */

typedef enum {
    ActMode, // lance le mode `value`
    ActPage, // ouvre la page de menu `value`
    ActSound,
    ActTheme,
    ActZone, // ville ou se trouve le Flipper
    ActHelp, // ouvre le guide de l'app
    ActDeck, // grand ecran (boitier Flipverse Deck)
} MenuAction;

typedef struct {
    const char* label;
    uint8_t action;
    uint8_t value;
} MenuItem;

typedef struct {
    const char* title;
    const MenuItem* items;
    uint8_t count;
} MenuPage;

typedef struct {
    void (*enter)(App* app);
    void (*tick)(App* app);
    void (*draw)(Canvas* canvas, App* app);
    void (*input)(App* app, InputKey key, InputType type);
} Module;

extern const MenuPage menu_pages[]; // page 0 = menu principal
extern const HelpTopic help_topics[]; // aide de l'app (help_*.c)
extern const uint8_t help_topic_count;
const Module* module_of(Mode mode);
void app_init(App* app); // une fois au lancement, apres la lecture des reglages communs
void app_background(App* app); // appele a chaque tick, quel que soit l'ecran
void app_exit(App* app); // en quittant : coupe le materiel, enregistre ce qui attend
int32_t hh_main(void); // boucle principale (main.c), appelee par le point d'entree de chaque app

/* ---------- help.c ---------- */

const HelpTopic* help_find(HelpKind kind, uint8_t value);
void help_open(App* app, const HelpTopic* topic);
void help_draw(Canvas* canvas, App* app);
void help_input(App* app, InputKey key, InputType type);

/* ---------- core.c ---------- */

void hh_init(App* app);
void hh_enter(App* app, Mode mode); // change d'ecran (remet son etat a zero)
void hh_tick(App* app);
void hh_draw(Canvas* canvas, App* app);
bool hh_input(App* app, InputKey key, InputType type); // false = quitter l'app
void hh_exit(App* app); // appele par main.c en quittant, avant de tout liberer

/* ---------- gfx.c ---------- */

void hh_fg(Canvas* canvas, const App* app);
void hh_bg(Canvas* canvas, const App* app);
void hh_box(Canvas* canvas, int32_t x, int32_t y, int32_t w, int32_t h); // rectangle plein, rogne a l'ecran
void hh_big_text(Canvas* canvas, int32_t x, int32_t y, const char* str, uint8_t scale);
void hh_big_center(Canvas* canvas, int32_t y, const char* str, uint8_t scale);
void hh_font_small(Canvas* canvas); // petite police 5x7, sur tous les firmwares (FontBatteryPercent)
void hh_sprite(Canvas* canvas, int32_t x, int32_t y, const uint16_t* rows, uint8_t w, uint8_t h);
void hh_clip(int32_t y0, int32_t y1); // limite hh_box (et donc le gros texte) a ces lignes
void hh_clip_reset(void);

int8_t hh_sin(uint8_t angle); // 256 unites par tour, resultat -127..127
int8_t hh_cos(uint8_t angle);
uint8_t hh_bayer(int32_t x, int32_t y); // seuil de tramage 4 x 4, 8..248

void fb_clear(uint8_t fb[HH_H][HH_W / 8]);
void fb_set(uint8_t fb[HH_H][HH_W / 8], int32_t x, int32_t y);
void fb_draw(Canvas* canvas, const App* app, uint8_t fb[HH_H][HH_W / 8]);

void term_clear(Term* term);
void term_newline(Term* term);
void term_putc(Term* term, char ch);
void term_puts(Term* term, const char* str);
void term_setline(Term* term, const char* str);
void term_draw(Canvas* canvas, const Term* term, bool cursor);

/* ---------- zones.c ---------- */

int32_t cal_days(int32_t year, int32_t month, int32_t day); // jours depuis le 01.01.1970
void cal_date(int32_t days, int32_t* year, int32_t* month, int32_t* day);
int32_t cal_weekday(int32_t days); // 0 = lundi ... 6 = dimanche
int32_t cal_iso_week(int32_t days);
int32_t cal_month_days(int32_t year, int32_t month);

const Zone* zone_get(uint8_t index);
int32_t zone_offset_at(uint8_t zone, int32_t utc_min); // decalage UTC en minutes, ete compris
int32_t hh_now_utc(const App* app, uint8_t* second); // minutes UTC depuis 1970
void zone_convert(
    uint8_t home,
    uint8_t target,
    uint16_t year,
    uint8_t month,
    uint8_t day,
    uint8_t hour,
    uint8_t minute,
    ZoneTime* out);

/* ---------- modules ---------- */

void props_enter(App* app);
void props_tick(App* app);
void props_draw(Canvas* canvas, App* app);
void props_input(App* app, InputKey key, InputType type);

void boot_enter(App* app);
void boot_tick(App* app);
void boot_draw(Canvas* canvas, App* app);
void boot_input(App* app, InputKey key, InputType type);

void savers_enter(App* app);
void savers_tick(App* app);
void savers_draw(Canvas* canvas, App* app);
void savers_input(App* app, InputKey key, InputType type);

void demo_enter(App* app);
void demo_tick(App* app);
void demo_draw(Canvas* canvas, App* app);
void demo_input(App* app, InputKey key, InputType type);

void clocks_enter(App* app);
void clocks_tick(App* app);
void clocks_draw(Canvas* canvas, App* app);
void clocks_input(App* app, InputKey key, InputType type);
void clocks_background(App* app); // appele a chaque tick, quel que soit l'ecran

void sky_enter(App* app);
void sky_tick(App* app);
void sky_draw(Canvas* canvas, App* app);
void sky_input(App* app, InputKey key, InputType type);

/* sat.c */
double sat_dfloor(double x);
double sat_dmod(double x, double m); // reste dans [0, m[
double sat_dsqrt(double x);
bool tle_parse(Satellite* sat, const char* name, const char* line1, const char* line2);
bool sat_init(Satellite* sat);
bool sat_propagate(const Satellite* sat, double tsince_min, Vec3* pos, Vec3* vel);
double sat_jd(int32_t unix_s);
float sat_gmst(double jd);
void sat_teme_to_ecef(const Vec3* teme, float gmst, Vec3* ecef);
void sat_geodetic(const Vec3* ecef, float* lat, float* lon, float* alt);
void sat_observer(Observer* obs, float lat_deg, float lon_deg);
void sat_look_angles(const Observer* obs, const Vec3* ecef, float* az, float* el, float* range);
void sat_sun_dir(double jd, Vec3* dir);
bool sat_sunlit(const Vec3* teme, const Vec3* sun);
float sat_sun_elevation(const Observer* obs, const Vec3* sun, float gmst);
bool sat_state(const Satellite* sat, const Observer* obs, int32_t unix_s, float frac, SatView* out);
void pass_search_start(PassSearch* ps, int32_t from_unix);
bool pass_search_step(const Satellite* sat, const Observer* obs, PassSearch* ps, int32_t steps);

void space_enter(App* app);
void space_tick(App* app);
void space_draw(Canvas* canvas, App* app);
void space_input(App* app, InputKey key, InputType type);

void astro_enter(App* app);
void astro_tick(App* app);
void astro_draw(Canvas* canvas, App* app);
void astro_input(App* app, InputKey key, InputType type);

void ships_enter(App* app);
void ships_tick(App* app);
void ships_draw(Canvas* canvas, App* app);
void ships_input(App* app, InputKey key, InputType type);

void marine_enter(App* app);
void marine_tick(App* app);
void marine_draw(Canvas* canvas, App* app);
void marine_input(App* app, InputKey key, InputType type);

void eclipse_enter(App* app);
void eclipse_tick(App* app);
void eclipse_draw(Canvas* canvas, App* app);
void eclipse_input(App* app, InputKey key, InputType type);

void orbit_enter(App* app);
void orbit_tick(App* app);
void orbit_draw(Canvas* canvas, App* app);
void orbit_input(App* app, InputKey key, InputType type);

// Lieu le plus proche ou ocean d'un point (latitude, longitude en radians), space.c
void space_describe_place(char* out, size_t size, float lat, float lon);

void docking_enter(App* app);
void docking_tick(App* app);
void docking_draw(Canvas* canvas, App* app);
void docking_input(App* app, InputKey key, InputType type);

/* celestial.c : positions du ciel, sans affichage */
typedef struct {
    int32_t day; // jours depuis J2000.0 (2000-01-01 12:00 UTC)
    float frac; // fraction de jour, 0 a 1
} CelTime;

typedef struct {
    float ra, dec; // degres, equinoxe de la date
    float eot_min; // equation du temps (temps vrai - temps moyen), minutes
    float dist_au;
} CelSun;

CelTime cel_time(int32_t unix_s);
float cel_centuries(CelTime t); // siecles juliens depuis J2000
float cel_gmst(CelTime t); // temps sideral moyen de Greenwich, degres
void cel_precess(float ra, float dec, float T, float* ra_out, float* dec_out); // J2000 -> date
void cel_altaz(float ra, float dec, float lst, float lat, float* alt, float* az); // degres, azimut depuis le nord
void cel_sun(CelTime t, CelSun* sun);
float cel_refraction(float apparent_alt); // minutes d'arc
float cel_dip(float eye_m); // depression de l'horizon, minutes d'arc
float cel_sun_semidiameter(float dist_au); // minutes d'arc
float cel_sun_parallax(float alt); // minutes d'arc
float cel_moon_illumination(CelTime t); // 0 a 1

/* moon.c : Lune et Soleil precis, eclipses (sans affichage) ; types plus haut */

void moon_position(int32_t unix_s, CelBody* out);
void moon_sun_position(int32_t unix_s, CelBody* out);
void moon_topocentric(const CelBody* geo, int32_t unix_s, float lat_deg, float lon_deg, CelBody* topo);
void moon_altaz(int32_t unix_s, const CelBody* topo, float lat_deg, float lon_deg, float* alt, float* az);
float moon_semidiameter(float dist_km, float radius_km); // degres
float moon_elong_deg(int32_t unix_s); // longitude Lune - Soleil, 0 a 360
int32_t moon_phase_time(int32_t near_unix, float elongation); // 0 : nouvelle lune, 180 : pleine lune
bool moon_eclipse_at(int32_t t_syzygy, bool solar, float lat_deg, float lon_deg, Eclipse* out);

/* aero.c : formules de l'aviation (pieds, noeuds, hPa, degres C) */
float aero_wrap360(float deg);
bool aero_wind_triangle(float tc, float tas, float wdir, float wspd, float* heading, float* gs, float* wca);
void aero_wind_components(float runway, float wdir, float wspd, float* head, float* cross); // cross > 0 : de droite
float aero_isa_temp_c(float alt_ft);
float aero_isa_pressure_hpa(float alt_ft);
float aero_isa_density(float alt_ft); // kg/m3
float aero_speed_of_sound_kt(float temp_c);
float aero_pressure_alt_ft(float elev_ft, float qnh_hpa);
float aero_density_alt_ft(float pa_ft, float oat_c);
float aero_tas_kt(float cas_kt, float pa_ft, float oat_c, float* mach);

void squawk_prefs_init(App* app);
void squawk_enter(App* app);
void squawk_tick(App* app);
void squawk_draw(Canvas* canvas, App* app);
void squawk_input(App* app, InputKey key, InputType type);

/* elements.c : tableau periodique (donnees generees par tools/gen_elements.py) */
typedef enum {
    ChemNonmetal,
    ChemNoble,
    ChemAlkali,
    ChemAlkaline,
    ChemMetalloid,
    ChemHalogen,
    ChemPostTransition,
    ChemTransition,
    ChemLanthanide,
    ChemActinide,
} ChemCategory;

typedef struct {
    char symbol[4];
    const char* name;
    float mass; // g/mol (isotope le plus stable pour les elements sans masse standard)
    uint8_t category; // ChemCategory
    uint8_t group; // 1..18, 0 : lanthanide ou actinide
    uint8_t period;
    uint8_t state; // a 20 degres C : 0 solide, 1 liquide, 2 gaz, 3 inconnu
    bool bracket; // pas de masse atomique standard : nombre de masse entre crochets
    bool sublimes; // boil_k est alors la temperature de sublimation
    uint16_t en100; // electronegativite de Pauling x 100 (0 : inconnue)
    uint16_t melt_k, boil_k; // K (0 : inconnu)
    float density; // g/cm3 (solides, liquides) ou g/L (gaz) ; 0 : inconnue
    int16_t year; // decouverte (0 : antiquite)
    const char* config; // configuration electronique abregee
} Element;

extern const Element chem_elements[118];
const Element* chem_element(uint8_t z); // 1..118
void chem_position(uint8_t z, uint8_t* row, uint8_t* col); // case du tableau : ligne 0..8, colonne 0..17
uint8_t chem_at(uint8_t row, uint8_t col); // element d'une case (0 : vide)
float chem_molar_mass(const uint8_t* z, const uint8_t* n, uint8_t count);
const char* chem_category_name(uint8_t category);

void mendeleev_prefs_init(App* app);
void mendeleev_enter(App* app);
void mendeleev_tick(App* app);
void mendeleev_draw(Canvas* canvas, App* app);
void mendeleev_input(App* app, InputKey key, InputType type);

/* rocket.c : vol d'une fusee modele reduit */
extern const Motor rocket_motors[];
extern const uint8_t rocket_motor_count;
float rocket_thrust(const Motor* m, float t);
void rocket_simulate(const Motor* m, const RocketSpec* r, RocketFlight* out);
const RocketClass* rocket_class(uint8_t index);
uint8_t rocket_class_count(void);
uint8_t rocket_class_of(float impulse);
uint8_t rocket_best_delay(const Motor* m, float ideal_s); // 255 : aucun retard
float rocket_chute_diameter_m(float mass_g, float descent_ms, float cd);

void liftoff_prefs_init(App* app);
void liftoff_enter(App* app);
void liftoff_tick(App* app);
void liftoff_draw(Canvas* canvas, App* app);
void liftoff_input(App* app, InputKey key, InputType type);

void touchdown_prefs_init(App* app);
void touchdown_enter(App* app);
void touchdown_tick(App* app);
void touchdown_draw(Canvas* canvas, App* app);
void touchdown_input(App* app, InputKey key, InputType type);

/* slingshot.c */
typedef struct {
    float x, y; // centre (pixels), ou centre de l'orbite
    float orbit_r; // 0 : immobile
    float period; // ticks pour un tour (negatif : sens inverse)
    float phase; // degres au debut du niveau
    float gm; // gravite, pixels^3 / tick^2
    uint8_t radius; // pixels
    uint8_t style;
} SlingBody;

typedef struct {
    const char* name;
    float sx, sy; // depart
    float tx, ty; // cible
    uint8_t target_r;
    uint8_t bodies;
    SlingBody body[4];
    uint8_t preview; // points de trajectoire montres avant le tir
    uint8_t par; // carburant pour 3 etoiles
    uint8_t boosts;
} SlingLevel;

const SlingLevel* sling_level(uint8_t index);
void sling_body_pos(const SlingBody* b, uint32_t t, float* x, float* y);
// Un pas de vol (un quart de tick) ; renvoie 0 en vol, 1 cible atteinte, 2 ecrase, 3 perdu
uint8_t sling_step(const SlingLevel* lv, uint32_t t, float* px, float* py, float* vx, float* vy);
uint8_t sling_launch_speed_fuel(uint8_t power); // carburant d'un tir
void sling_launch(uint8_t power, float angle, float* vx, float* vy);

void slingshot_prefs_init(App* app);
void slingshot_enter(App* app);
void slingshot_tick(App* app);
void slingshot_draw(Canvas* canvas, App* app);
void slingshot_input(App* app, InputKey key, InputType type);

/* hw.c : bus I2C du connecteur GPIO (C0 SCL broche 16, C1 SDA broche 15) et sortie 5 V */
bool hw_i2c_probe(uint8_t addr7);
bool hw_i2c_read(uint8_t addr7, uint8_t reg, uint8_t* data, size_t len); // prend et rend le bus
bool hw_i2c_write(uint8_t addr7, uint8_t reg, uint8_t value);
uint8_t hw_i2c_scan(uint8_t* found, uint8_t max);
bool hw_otg_on(void); // allume le 5 V (broche 1) s'il est eteint ; retient qu'on l'a allume
void hw_otg_off(void); // l'eteint seulement si on l'a allume
bool hw_otg_is_on(void);
void hw_expansion_pause(void); // coupe le service Expansion (ligne EXTI 7, partagee avec A7)
void hw_expansion_resume(void); // le relance avec les reglages de l'utilisateur

/* bmp280.c : capteur de pression BMP280 / BME280 */
typedef struct {
    uint16_t t1;
    int16_t t2, t3;
    uint16_t p1;
    int16_t p2, p3, p4, p5, p6, p7, p8, p9;
} Bmp280Calib;

typedef struct {
    bool ok;
    uint8_t addr; // 7 bits
    uint8_t chip; // 0x58 BMP280, 0x60 BME280
    Bmp280Calib calib;
} Bmp280;

bool bmp280_begin(Bmp280* dev); // cherche a 0x76 puis 0x77, mode normal, 16x, filtre IIR 4
bool bmp280_read(Bmp280* dev, float* pascal, float* celsius);
int32_t bmp280_compensate_t(const Bmp280Calib* c, int32_t adc_t, int32_t* t_fine); // centiemes de degre
uint32_t bmp280_compensate_p(const Bmp280Calib* c, int32_t adc_p, int32_t t_fine); // Pa x 256

/* vario.c : altitude et vitesse verticale filtrees (Kalman) */
typedef struct {
    bool init;
    float h, v; // m, m/s
    float p00, p01, p11;
} Vario;

float vario_altitude(float pascal, float qnh_pa); // atmosphere standard
float vario_qnh_for(float pascal, float altitude_m);
void vario_update(Vario* k, float altitude_m, float dt);

/* mpu6050.c : accelerometre MPU6050 par sa FIFO, 100 echantillons par seconde */
typedef struct {
    bool ok;
    uint8_t addr;
    uint8_t who;
    uint32_t samples, resets;
} Mpu6050;

bool mpu6050_begin(Mpu6050* dev);
// Lit au plus `max` echantillons (g) ; renvoie leur nombre, -1 si le capteur ne repond plus
int32_t mpu6050_read(Mpu6050* dev, float (*out)[3], int32_t max);

/* seismo.c : sismographe, sans affichage */
#define SEISMO_RATE 100 // Hz
#define QUAKE_MAX   8

typedef struct {
    uint32_t start; // UTC
    uint16_t duration_s;
    uint16_t pga_mg; // acceleration horizontale maximale
    uint8_t freq10; // frequence dominante, dixiemes de Hz
    uint8_t mmi10; // intensite de Mercalli x 10
} Quake;

typedef struct {
    float base[3], hp[3], prev[3]; // gravite (passe-bas) et mouvement (passe-haut)
    float sta, lta;
    bool triggered;
    uint32_t n; // echantillons recus
    uint32_t trig_n;
    float peak_h; // g
    uint32_t crossings;
    float last_x;
    float swing; // plus grand ecart depuis le dernier passage par zero
    uint32_t first_cross, last_cross; // echantillons du premier et du dernier passage compte
    Quake current;
    bool event_ready; // un seisme vient de finir
} Seismo;

void seismo_init(Seismo* s);
// Un echantillon (g) ; renvoie true quand le detecteur se declenche
bool seismo_push(Seismo* s, const float a[3], float threshold, uint32_t now_utc);
float seismo_ratio(const Seismo* s);
float seismo_mmi(float pga_g); // intensite de Mercalli (Wald 1999)
const char* seismo_roman(float mmi);
void seismo_tilt(const Seismo* s, float* x_deg, float* y_deg);

void thermal_prefs_init(App* app);
void thermal_enter(App* app);
void thermal_tick(App* app);
void thermal_draw(Canvas* canvas, App* app);
void thermal_input(App* app, InputKey key, InputType type);
void thermal_background(App* app);
void thermal_exit(App* app);

/* rs41.c : decodeur des trames des radiosondes Vaisala RS41 */
#define RS41_FRAME_LEN 320

typedef struct {
    float bit_us; // duree d'un bit (4800 bauds)
    uint32_t win_hi, win_lo; // les 64 derniers bits recus, le plus recent en bas
    bool synced, inverted;
    uint16_t nbits;
    uint8_t frame[RS41_FRAME_LEN];
} Rs41;

typedef struct {
    uint16_t frame_nb;
    char serial[9];
    bool time_ok, pos_ok;
    uint32_t unix_s; // temps GPS, en UTC
    float lat, lon, alt; // degres, m
    float ve, vn, vu; // m/s
    uint8_t sats;
} Rs41Frame;

void rs41_init(Rs41* r);
// Une suite de bits egaux (niveau, duree en us) ; renvoie true quand une trame est complete
bool rs41_feed(Rs41* r, bool level, uint32_t duration_us);
// Trame recue (brouillee) -> donnees ; false si l'en-tete du bloc 0x79 ou son CRC ne vont pas
bool rs41_parse(const uint8_t raw[RS41_FRAME_LEN], Rs41Frame* out);

void sonde_prefs_init(App* app);
void sonde_enter(App* app);
void sonde_tick(App* app);
void sonde_draw(Canvas* canvas, App* app);
void sonde_input(App* app, InputKey key, InputType type);
void sonde_background(App* app);
void sonde_exit(App* app);

void uplink_prefs_init(App* app);
void uplink_enter(App* app);
void uplink_tick(App* app);
void uplink_draw(Canvas* canvas, App* app);
void uplink_input(App* app, InputKey key, InputType type);
void uplink_background(App* app);

void becquerel_prefs_init(App* app);
void becquerel_enter(App* app);
void becquerel_tick(App* app);
void becquerel_draw(Canvas* canvas, App* app);
void becquerel_input(App* app, InputKey key, InputType type);
void becquerel_background(App* app);
void becquerel_exit(App* app);

void richter_prefs_init(App* app);
void richter_enter(App* app);
void richter_tick(App* app);
void richter_draw(Canvas* canvas, App* app);
void richter_input(App* app, InputKey key, InputType type);
void richter_background(App* app);
void richter_exit(App* app);

/* tools.c */
void tools_load(App* app);
void tools_touch(App* app); // un choix a change : tools.bin sera enregistre
void tools_background(App* app); // appele a chaque tick par les apps qui ont des outils
void tools_flush(App* app); // enregistre tout de suite un changement en attente
// Reglages d'une app dans son propre fichier : app->cfg recoit d'abord ses valeurs par defaut,
// prefs_open les remplace par celles du fichier (meme magic ; un fichier plus court ou plus long
// d'une autre version donne ses premiers octets, les champs ne sont qu'ajoutes a la fin).
void prefs_open(App* app, const char* file, uint32_t magic, size_t size);
void prefs_touch(App* app); // enregistre 1 s apres le dernier changement
void prefs_background(App* app);
void prefs_flush(App* app);
void tools_header(Canvas* canvas, App* app, const char* title, const char* right);
void tools_field(Canvas* canvas, App* app, int32_t x, int32_t y, int32_t w, const char* label, const char* value, bool selected);
void tools_hint(Canvas* canvas, App* app, const char* text);
int32_t tools_degree_mark(Canvas* canvas, int32_t x, int32_t y_base, int32_t cap); // signe degre dessine
void tools_field_deg(Canvas* canvas, App* app, int32_t x, int32_t y, int32_t w, const char* label, const char* number, bool selected);
void marine_load_settings(App* app); // reglages de Marlin (marine.bin), pour nav.c
void tools_fixed(char* out, size_t size, float value, uint8_t decimals); // nombre a virgule fixe
void tools_si(char* out, size_t size, float value, const char* unit); // 3 chiffres + prefixe SI
void tools_duration(char* out, size_t size, float seconds); // 1/250 s, 2.5 s, 4 min 16 s
void tools_distance(char* out, size_t size, float mm); // 45 cm, 2.35 m, 120 m
float tools_e_series(float value, uint8_t series, int8_t direction); // 0 = proche, 1 = au-dessus
const char* tools_e_label(uint16_t significant, uint8_t digits); // "E12", "E24", "E96" ou NULL
uint8_t tools_step(uint8_t index, uint8_t count, int32_t delta); // index borne dans [0, count[

void onset_enter(App* app);
void onset_tick(App* app);
void onset_draw(Canvas* canvas, App* app);
void onset_input(App* app, InputKey key, InputType type);

void bench_enter(App* app);
void bench_tick(App* app);
void bench_draw(Canvas* canvas, App* app);
void bench_input(App* app, InputKey key, InputType type);

void sextant_enter(App* app);
void sextant_tick(App* app);
void sextant_draw(Canvas* canvas, App* app);
void sextant_input(App* app, InputKey key, InputType type);

void nav_enter(App* app);
void nav_tick(App* app);
void nav_draw(Canvas* canvas, App* app);
void nav_input(App* app, InputKey key, InputType type);

void radio_enter(App* app);
void radio_tick(App* app);
void radio_draw(Canvas* canvas, App* app);
void radio_input(App* app, InputKey key, InputType type);
