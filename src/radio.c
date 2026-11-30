/*
 * Flippywood - src/radio.c
 * Utilise par : Flippywood
 *
 * Ondes courtes : une petite encyclopedie des signaux radio celebres,
 * presentee comme un recepteur de radioamateur.
 *
 * Le Flipper ne capte pas ces frequences (son module radio couvre 300-928 MHz) :
 * les sons et le decodeur sont des simulations fideles au format de chaque station.
 * DCF77, WWV et les balises NCDXF sont simules en temps reel a partir de l'horloge.
 *
 * Gauche / Droite : station precedente / suivante
 * OK              : couper / remettre le son
 * Bas / Haut      : recepteur -> decodeur -> fiche (Haut / Bas font defiler la fiche)
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

typedef enum {
    CatMarker,
    CatNumbers,
    CatTime,
    CatUtility,
    CatLegend,
} Category;

typedef enum {
    StActive,
    StInactive,
    StDormant,
    StSpecial,
} Status;

typedef enum {
    SndBuzzer,
    SndPip,
    SndSqueaky,
    SndPoacher,
    SndCherry,
    SndRhapsody,
    SndEnglishMan,
    SndMorseNumbers,
    SndHm01,
    SndDcf77,
    SndWwv,
    SndBeacon,
    SndIss,
    SndVolmet,
    SndWoodpecker,
    SndSaq,
    SndRussian7Male,
    SndRussian7Female,
    SndRussianMan,
    SndOblique,
    SndCherta,
    SndNewStar,
    SndParrot,
    SndFarsi,
    SndAtencion,
    SndNato,
    SndEam,
    SndChu,
    SndMorseCut,
    SndM01,
} Sound;

// Grille horaire : un creneau = des jours, une heure UTC, et jusqu'a 3 emissions
// identiques a 20 minutes d'intervalle, chacune sur sa frequence (cas des stations russes).
typedef struct {
    uint8_t days; // bit 0 = lundi ... bit 6 = dimanche
    uint16_t minute; // heure UTC de la 1re emission, en minutes depuis minuit
    uint16_t khz[3];
} Slot;

#define MON 0x01
#define TUE 0x02
#define WED 0x04
#define THU 0x08
#define FRI 0x10
#define SAT 0x20
#define SUN 0x40
#define DAILY 0x7F
#define WEEKDAYS 0x1F
#define HM(h, m) ((h) * 60 + (m))

typedef enum {
    SchedNone, // plus d'emission (archive)
    Sched247, // en continu
    SchedSlots, // grille horaire connue
    SchedIrregular, // actif sans horaire fixe : voir la note
} SchedKind;

typedef struct {
    const char* name;
    const char* nick;
    uint32_t freq; // centiemes de kHz
    const char* mode;
    uint8_t cat;
    uint8_t status;
    uint8_t sound;
    const char* info;
    uint8_t sched;
    uint8_t duration; // duree d'une emission, en minutes
    const Slot* slots;
    uint8_t slot_count;
    const char* note; // horaires irreguliers, ou precision
} Station;

#define LISTEN_HF "\nListen live on a WebSDR, e.g. websdr.ewi.utwente.nl (0-29 MHz)."


/* ---------- Grilles horaires ----------
 * Releves d'octobre 2026 (lettre "Numbers & Oddities" n. 349, d'apres les logs de Priyom
 * et des ecouteurs). Les jours et heures sont stables ; les frequences russes changent
 * en general chaque mois : celles-ci sont les dernieres relevees.
 */

static const Slot sched_e07[] = {{TUE | FRI, HM(15, 0), {17461, 16161, 14361}}};
static const Slot sched_v07[] = {{SUN, HM(2, 0), {18217, 16317, 15817}}};
static const Slot sched_s06[] = {{WEEKDAYS, HM(4, 0), {11616, 9322, 0}}};
static const Slot sched_m12[] = {
    {TUE | THU, HM(13, 0), {13409, 12195, 11526}},
    {SUN | MON, HM(19, 0), {13409, 12195, 11526}},
};
static const Slot sched_m14[] = {{WEEKDAYS, HM(5, 0), {12211, 10243, 0}}};
static const Slot sched_m01[] = {
    {TUE | THU, HM(18, 0), {5475, 0, 0}},
    {TUE | THU, HM(20, 0), {5020, 0, 0}},
    {SAT, HM(15, 0), {6260, 0, 0}},
    {SUN, HM(7, 0), {6510, 0, 0}},
};
static const Slot sched_v28[] = {
    {DAILY, HM(12, 0), {3045, 0, 0}},
    {DAILY, HM(22, 0), {3045, 0, 0}},
};
static const Slot sched_v32[] = {
    {DAILY, HM(2, 0), {7910, 0, 0}},
    {DAILY, HM(18, 0), {7910, 0, 0}},
};

#define SLOTS(table) table, COUNT_OF(table)

/* ---------- Les stations ---------- */

static const Station stations[] = {
    {"UVB-76",
     "The Buzzer",
     462500,
     "USB",
     CatMarker,
     StActive,
     SndBuzzer,
     "Freq: 4625 kHz (also 6998 kHz since 2015)\n"
     "Mode: AM, lower sideband suppressed\n"
     "Origin: Russian armed forces\n"
     "On air: since at least 1982\n\n"
     "A short, rasping buzz repeats about 25 times a minute, day and night. Now and then the "
     "buzz stops and a voice reads a short coded message in Russian. Its purpose has never been "
     "officially confirmed; a channel marker for a military network is the usual theory." LISTEN_HF,
     Sched247, 0, NULL, 0,
     "The buzz runs day and night. Voice messages, read live by an operator, come at random times: sometimes several a day, sometimes none for weeks."},
    {"The Pip",
     "S30",
     544800,
     "USB",
     CatMarker,
     StActive,
     SndPip,
     "Freq: 5448 kHz by day, 3756 kHz at night\n"
     "Mode: USB\n"
     "Origin: Russian armed forces\n"
     "On air: since August 1986\n\n"
     "Short beeps, about 50 a minute, around the clock, sometimes interrupted by a coded voice "
     "message in Russian. Russian listeners attribute it to a communication centre of the North "
     "Caucasus military district. Sister station of the Buzzer and the Squeaky Wheel." LISTEN_HF,
     Sched247, 0, NULL, 0,
     "The pips run day and night, on 5448 kHz by day and 3756 kHz at night. Voice messages come at random times."},
    {"Squeaky Wheel",
     "S32",
     536700,
     "USB",
     CatMarker,
     StActive,
     SndSqueaky,
     "Freq: 5367 kHz by day, 3363.5 kHz at night\n"
     "Mode: USB, plus CW on 5361 / 4108 kHz\n"
     "Origin: Russia, possibly near Rostov-on-Don\n"
     "On air: since 2000\n\n"
     "Named after its old marker, a two-tone squeak. It became a pair of tones in 2008 and a "
     "low-tone pip in August 2023. Between markers, operators send propagation checks and "
     "'Monolith' messages, mostly to the collective callsign Alfa-45, repeated in Morse." LISTEN_HF,
     Sched247, 0, NULL, 0, "Voice and Morse messages come at irregular times."},
    {"Lincolnshire Poacher",
     "E03",
     1154500,
     "USB",
     CatNumbers,
     StInactive,
     SndPoacher,
     "Freq: 5422 to 16084 kHz\n"
     "Mode: USB (from Cyprus)\n"
     "Origin: UK, believed MI6 (speculative)\n"
     "On air: mid-1970s to July 2008\n\n"
     "Opened with the first bars of the English folk song 'The Lincolnshire Poacher', played "
     "over and over. A synthetic female voice with an English accent then read groups of five "
     "figures, the last figure of each group a little higher. Direction finding pointed to RAF "
     "Akrotiri in Cyprus. The messages were most likely for agents using one-time pads. Last "
     "heard on 2 July 2008.",
     SchedNone, 0, NULL, 0, "Off air since July 2008."},
    {"Cherry Ripe",
     "E03a",
     2047400,
     "USB",
     CatNumbers,
     StInactive,
     SndCherry,
     "Freq: about 14 to 25 MHz\n"
     "Mode: USB\n"
     "Origin: believed British or Australian intelligence\n"
     "On air: until December 2009\n\n"
     "Sister station of the Lincolnshire Poacher, aimed at Asia. Same synthetic voice and "
     "five-figure groups, but its interval tune was the 1825 song 'Cherry Ripe'. Thought to "
     "transmit from Guam, then from Humpty Doo in Australia's Northern Territory. It may have "
     "taken over the Poacher's traffic after 2008.",
     SchedNone, 0, NULL, 0, "Off air since December 2009."},
    {"Swedish Rhapsody",
     "G02",
     573300,
     "AM",
     CatNumbers,
     StInactive,
     SndRhapsody,
     "Freq: 5733 to 11525 kHz\n"
     "Mode: AM\n"
     "Origin: Poland (SB, then UOP)\n"
     "On air: 1960s or earlier to April 1998\n\n"
     "A music box played a few bars, then a high female voice, often taken for a child, read the "
     "call in German: 'Achtung', five-figure groups each said twice, then 'Ende'. Listeners "
     "named it after Alfven's Swedish Rhapsody; Polish intelligence later named the tune the "
     "Luxembourg Polka. Last heard on 9 April 1998.",
     SchedNone, 0, NULL, 0, "Off air since April 1998."},
    {"English Man",
     "E06",
     557100,
     "USB",
     CatNumbers,
     StActive,
     SndEnglishMan,
     "Freq: changes with each schedule\n"
     "Mode: USB + carrier\n"
     "Origin: Russia ('Russian 6' operator)\n"
     "On air: since the 1970s\n\n"
     "A synthetic male voice in English. A 3-figure ID, a second ID said twice, the group count, "
     "then five-figure groups each said twice, and the end marker 00000 that gave this family "
     "its nickname. About ten minutes before a message, a test tone and the ID are sent. Messages "
     "are usually repeated the next day." LISTEN_HF,
     SchedIrregular, 0, NULL, 0, "No fixed weekly slot in the October 2026 logs: only test transmissions during Russian exercises (around 10755 kHz). Earlier in 2026 it ran on Saturdays at 16:00 and Sundays at 07:30 UTC."},
    {"English Man 000",
     "E07",
     1746100,
     "USB",
     CatNumbers,
     StActive,
     SndRussian7Male,
     "Freq: changes monthly (Oct 2026: 17461, 16161, 14361 kHz)\n"
     "Mode: USB\n"
     "Origin: Russia ('Russian 7' operator), Moscow\n"
     "On air: active, twice a week\n\n"
     "A synthetic male voice in English: a 3-figure ID said three times, the message count, "
     "group/count pairs said twice, then five-figure groups and the end marker 000 000. Each "
     "schedule runs three identical transmissions 20 minutes apart, each 1-2 MHz higher or "
     "lower; a null message skips the third one." LISTEN_HF,
     SchedSlots, 5, SLOTS(sched_e07), NULL},
    {"Spanish Lady",
     "V07",
     1821700,
     "USB",
     CatNumbers,
     StActive,
     SndRussian7Female,
     "Freq: changes monthly (Oct 2026: 18217, 16317, 15817 kHz)\n"
     "Mode: USB\n"
     "Origin: Russia ('Russian 7' operator), Khabarovsk\n"
     "On air: since 1995\n\n"
     "The Spanish-language sister of E07: a female voice, the same format, the same 000 000 "
     "ending. First heard in 1995 from Europe; since 2011 it has transmitted from Khabarovsk in "
     "Russia's Far East, on Sundays. A local commercial broadcaster, Radio Vostok Rossii, has "
     "sometimes leaked into its audio.",
     SchedSlots, 5, SLOTS(sched_v07), NULL},
    {"Russian Man",
     "S06",
     1161600,
     "USB",
     CatNumbers,
     StActive,
     SndRussianMan,
     "Freq: changes (Oct 2026: 11616, 9322 kHz)\n"
     "Mode: USB + carrier\n"
     "Origin: Russia ('Russian 6' operator)\n"
     "On air: active, Monday to Friday\n\n"
     "The Russian-language voice of the E06 family. Most days it sends a null message: a "
     "3-figure ID read three times, looped for about four minutes, then the end marker 00000. "
     "About ten minutes before a real message it sends a test tone and its ID." LISTEN_HF,
     SchedSlots, 5, SLOTS(sched_s06), NULL},
    {"Oblique",
     "E11",
     1347000,
     "USB",
     CatNumbers,
     StActive,
     SndOblique,
     "Freq: many, 4 to 27 MHz (e.g. 5737, 13470, 20170 kHz)\n"
     "Mode: USB\n"
     "Origin: Poland ('Polish 11' operator), near Warsaw\n"
     "On air: active, several times a week\n\n"
     "A female voice in English. Null messages give a 3-figure ID followed by a '/' and a short "
     "fixed preamble. Real traffic (E11a, the 'Attention' messages) adds a group count and "
     "five-figure groups, paired, with a pause every ten. Its schedules follow UTC all year." LISTEN_HF,
     SchedIrregular, 0, NULL, 0,
     "Irregular: dozens of transmissions a month, between about 03:00 and 20:00 UTC, on many "
     "frequencies. Recurring slots in 2026: 5737 kHz at 20:00, 13470 kHz at 06:45 and 17:45, "
     "20170 kHz at 08:30 UTC."},
    {"Cherta",
     "S11a",
     1021300,
     "USB",
     CatNumbers,
     StActive,
     SndCherta,
     "Freq: varies (Oct 2026: 6433 to 23004 kHz)\n"
     "Mode: USB\n"
     "Origin: Poland ('Polish 11' operator), near Warsaw\n"
     "On air: active\n\n"
     "The Russian-language sister of E11. A female voice reads a 3-figure ID, 'Cherta', the "
     "group count, 'Vnimanie' (attention), five-figure groups and 'Konets' (end). Real traffic "
     "goes out at least once a month; the rest of the time it sends null messages with a count "
     "of 00." LISTEN_HF,
     SchedIrregular, 0, NULL, 0,
     "Semi-regular, twice a week per schedule but changing often. Seen in 2026: 8597 kHz "
     "around 07:00, 6480 kHz around 09:15, 10213 kHz around 18:50 UTC."},
    {"M12",
     "Morse numbers",
     644300,
     "CW",
     CatNumbers,
     StActive,
     SndMorseNumbers,
     "Freq: changes with each schedule\n"
     "Mode: CW (Morse)\n"
     "Origin: Russia ('Russian 7' operator)\n"
     "On air: active\n\n"
     "The Morse mode of the operator that also runs the E07 voice station, believed to be a "
     "Russian intelligence service. It keys figures in Morse at about 15 words per minute, then "
     "speeds up to 25-29 wpm for part of the message. Transmitters near Moscow and Khabarovsk." LISTEN_HF,
     SchedSlots, 5, SLOTS(sched_m12), NULL},
    {"M14",
     "Russian 6 CW",
     1221100,
     "CW",
     CatNumbers,
     StActive,
     SndMorseCut,
     "Freq: changes (Oct 2026: 12211, 10243 kHz)\n"
     "Mode: CW, USB with carrier\n"
     "Origin: Russia ('Russian 6' operator), Moscow\n"
     "On air: active, Monday to Friday\n\n"
     "The Morse mode of the operator behind E06 and S06: a 3-figure ID, group and count fields, "
     "and five-figure groups, at several speeds. A zero is often sent as a single dash, the "
     "Morse letter T." LISTEN_HF,
     SchedSlots, 5, SLOTS(sched_m14), NULL},
    {"M01",
     "Russian CW",
     547500,
     "CW",
     CatNumbers,
     StActive,
     SndM01,
     "Freq: Oct 2026: 5475, 5020, 6260, 6510 kHz\n"
     "Mode: CW\n"
     "Origin: Russia\n"
     "On air: since the 1970s\n\n"
     "One of the oldest Morse numbers stations still on air. A 3-figure ID, a second 3-figure "
     "group and the group count, then usually 30 five-figure groups, each sent twice, closed by "
     "'0 0 0'. The ID follows the season: 197 from November to February, 025 from May to "
     "August, 463 the rest of the year. Speed: 15 to 25 wpm." LISTEN_HF,
     SchedSlots, 10, SLOTS(sched_m01), NULL},
    {"New Star",
     "V13",
     1589000,
     "USB",
     CatNumbers,
     StActive,
     SndNewStar,
     "Freq: varies (2026: 8300, 15890, 16050, 18040, 21000 kHz...)\n"
     "Mode: USB with carrier\n"
     "Origin: Taiwan\n"
     "On air: active in bursts\n\n"
     "'New Star Broadcasting Station'. After a musical intro, a female voice in Mandarin "
     "announces the station and the program number, then reads about three messages of 30 to "
     "35 four-figure groups, paired. Five numbered programs share the daily slots; messages "
     "repeat for a week and change at midnight UTC on Sundays.",
     SchedIrregular, 0, NULL, 0,
     "Irregular but often nightly, between 00:00 and 03:30 UTC: on the hour, repeated on the "
     "half hour. Seen in 2026: 15890 kHz at 00:00, 18040 kHz at 00:30 UTC."},
    {"The Parrot",
     "V28",
     304500,
     "AM",
     CatNumbers,
     StActive,
     SndParrot,
     "Freq: drifting, 2900 to 5300 kHz (Oct 2026: around 3045 and 5490 kHz)\n"
     "Mode: AM\n"
     "Origin: North Korea, probably military\n"
     "On air: since November 2015\n\n"
     "Live operators, men and women, speak in Korean twice a day, in the local morning and "
     "evening. The transmitters are poor: drifting frequency, distorted audio, low power. It "
     "sometimes runs several transmissions in parallel, and is hard to hear beyond South Korea "
     "and Japan.",
     SchedSlots, 10, SLOTS(sched_v28), NULL},
    {"Farsi numbers",
     "V32",
     791000,
     "USB",
     CatNumbers,
     StActive,
     SndFarsi,
     "Freq: 7910 kHz, or 7842 kHz when jammed\n"
     "Mode: USB\n"
     "Origin: Boblingen near Stuttgart, Germany (traced by Priyom)\n"
     "On air: since 28 February 2026\n\n"
     "A male voice reads five-figure groups in Persian, with the word 'tavajjoh' (attention) "
     "said three times. It first appeared about 12 hours after the first strikes of the 2026 "
     "Iran war and was soon hit by a 'bubble jammer'. Priyom traced it to a transmitter site on "
     "a US military base; who runs it is not confirmed. The 18:00 UTC broadcast repeats the "
     "02:00 one." LISTEN_HF,
     SchedSlots, 20, SLOTS(sched_v32), NULL},
    {"HM01",
     "Cuban hybrid",
     1143500,
     "AM",
     CatNumbers,
     StDormant,
     SndHm01,
     "Freq: 9065 to 17480 kHz\n"
     "Mode: AM voice + digital data\n"
     "Origin: Cuba, believed Cuban intelligence\n"
     "On air: since about 2012, now hibernated\n\n"
     "A hybrid station: a Spanish female voice reads groups of figures, alternating with digital "
     "data bursts (RDFT, then DRM from 2022). It shares transmitters with Radio Habana Cuba, and "
     "the two sometimes end up on each other's frequencies. Close relative of the older Cuban "
     "voice station 'Atencion'.",
     SchedNone, 0, NULL, 0, "Hibernated: rare transmissions, no current schedule."},
    {"Atencion",
     "V02a",
     755500,
     "LSB",
     CatNumbers,
     StInactive,
     SndAtencion,
     "Freq: 7555 kHz and others\n"
     "Mode: LSB\n"
     "Origin: Cuba, DGI intelligence, Havana\n"
     "On air: 1997 to 2019\n\n"
     "A Spanish female voice opened with 'Atencion', then three five-figure message headers "
     "and the groups. It replaced the older V02 format in 1997 and was itself replaced by the "
     "hybrid HM01 in November 2012; after that it only appeared now and then, until 2019.",
     SchedNone, 0, NULL, 0, "Off air since 2019."},
    {"NATO Alphabet",
     "E10",
     1156500,
     "USB",
     CatNumbers,
     StInactive,
     SndNato,
     "Freq: 2 to 20 MHz (e.g. EZI on 9130 and 11565 kHz)\n"
     "Mode: USB + carrier (AM earlier)\n"
     "Origin: Israel, attributed to Mossad\n"
     "On air: 1960s-70s to March 2011\n\n"
     "Letters instead of figures: a female voice spelled everything in the NATO alphabet, from "
     "a 3-letter station ID such as EZI (Echo Zulu India) and the group count said twice, to "
     "five-letter groups. Several IDs (ART, EZI, FTJ, JSR, PCD, ULX, YHF...) shared 30-minute "
     "slots. Traffic rose during Middle East crises such as the Second Intifada and the 2003 "
     "invasion of Iraq.",
     SchedNone, 0, NULL, 0, "Off air since March 2011."},
    {"DCF77",
     "Time code",
     7750,
     "AM",
     CatTime,
     StActive,
     SndDcf77,
     "Freq: 77.5 kHz (long wave)\n"
     "Mode: AM second marks + phase code\n"
     "Origin: Mainflingen near Frankfurt, Germany (PTB)\n"
     "On air: continuous\n\n"
     "The time signal behind radio-controlled clocks across much of Europe, driven by PTB atomic "
     "clocks. At the start of each second the carrier drops to about 25% for 100 ms (bit 0) or "
     "200 ms (bit 1); second 59 has no mark. Bits 21 to 58 carry minute, hour, day, weekday, "
     "month and year in BCD with parity bits, valid for the next minute. The decoder view "
     "rebuilds the real code of the current minute." LISTEN_HF,
     Sched247, 0, NULL, 0,
     "A new time code every minute; second 59 has no mark. Heard about 2000 km away, day and night."},
    {"WWV",
     "NIST time",
     1000000,
     "AM",
     CatTime,
     StActive,
     SndWwv,
     "Freq: 2.5, 5, 10, 15, 20 MHz (+25 MHz test)\n"
     "Mode: AM\n"
     "Origin: NIST, Fort Collins, Colorado, USA\n"
     "On air: since 1923\n\n"
     "A 5 ms tick at 1000 Hz every second, except seconds 29 and 59. Each minute starts with an "
     "800 ms tone, 1500 Hz at the top of the hour, and a male voice announces UTC about 7.5 "
     "seconds before the minute. Its twin WWVH in Hawaii uses a female voice and 1200 Hz." LISTEN_HF,
     Sched247, 0, NULL, 0,
     "A voice gives the time every minute, after second 52. Geophysical alerts at minute 18 of each hour."},
    {"CHU",
     "Canada time",
     785000,
     "USB",
     CatTime,
     StActive,
     SndChu,
     "Freq: 3330, 7850, 14670 kHz\n"
     "Mode: USB with carrier\n"
     "Origin: National Research Council, Ottawa, Canada\n"
     "On air: continuous\n\n"
     "Each second is a 300 ms pulse at 1000 Hz, except second 29 and seconds 51 to 59. The "
     "minute pulse lasts half a second, the hour pulse a full second followed by nine silent "
     "seconds. After second 50 a voice announces UTC in French and English; seconds 31 to 39 "
     "carry a digital time code (300 bps FSK)." LISTEN_HF,
     Sched247, 0, NULL, 0,
     "A voice gives the time every minute after second 50, in French and English. Lower frequencies work best at night."},
    {"NCDXF beacons",
     "IARU",
     1410000,
     "CW",
     CatUtility,
     StActive,
     SndBeacon,
     "Freq: 14.100 / 18.110 / 21.150 / 24.930 / 28.200 MHz\n"
     "Mode: CW\n"
     "Origin: NCDXF / IARU, 18 sites worldwide\n"
     "On air: since 1979, continuous\n\n"
     "Eighteen beacons take turns on each frequency in a 3-minute cycle. Each one sends its "
     "callsign in Morse, then four one-second dashes at 100 W, 10 W, 1 W and 0.1 W: the ones you "
     "hear tell you which paths are open. The decoder shows the beacon on 14.100 MHz right now. "
     "Currently off air: VR2B, 5Z4B, YV5B." LISTEN_HF,
     Sched247, 0, NULL, 0,
     "Each beacon sends for 10 seconds on 14100 kHz, then moves up to 18110, 21150, 24930 and 28200 kHz: a full cycle takes 3 minutes."},
    {"ISS",
     "ARISS",
     14580000,
     "FM",
     CatUtility,
     StSpecial,
     SndIss,
     "Freq: 145.800 MHz voice / SSTV, 145.825 MHz APRS\n"
     "Mode: FM\n"
     "Origin: ARISS, International Space Station\n"
     "On air: school contacts and SSTV events\n\n"
     "Astronauts talk to schools over amateur radio, with callsigns such as NA1SS, RS0ISS or "
     "OR4ISS. During SSTV events the station sends slow-scan TV pictures (PD120 mode) on "
     "145.800 MHz. A handheld radio and a simple whip antenna are enough when it passes "
     "overhead. 145.825 MHz carries APRS packets.",
     SchedIrregular, 0, NULL, 0, "School contacts and SSTV events only, announced a few days ahead by ARISS and AMSAT."},
    {"Shannon VOLMET",
     "Aviation wx",
     550500,
     "USB",
     CatUtility,
     StActive,
     SndVolmet,
     "Freq: 5505 kHz (also 3413, 8957, 13264)\n"
     "Mode: USB\n"
     "Origin: Shannon Aeradio, Ireland\n"
     "On air: 24/7\n\n"
     "An automated voice reads aviation weather for the main European airports: hazardous "
     "weather warnings (SIGMET), forecasts and current observations, updated every 30 minutes. "
     "VOLMET comes from the French 'vol' and 'meteo'. The decoder shows a sample bulletin with "
     "invented data." LISTEN_HF,
     Sched247, 0, NULL, 0, NULL},
    {"HFGCS",
     "USAF EAM",
     1117500,
     "USB",
     CatUtility,
     StActive,
     SndEam,
     "Freq: 4724, 8992, 11175, 15016 kHz\n"
     "Mode: USB\n"
     "Origin: US Air Force, 13 ground stations run from Andrews AFB\n"
     "On air: 24/7\n\n"
     "The US Air Force's worldwide HF network. Its best-known traffic is the Emergency Action "
     "Message: a short preamble said twice, 'stand by, message follows', then a string of about "
     "30 letters and figures in the phonetic alphabet, used to command nuclear forces. "
     "Higher-priority 'Skyking' messages interrupt all other traffic." LISTEN_HF,
     Sched247, 0, NULL, 0, "Emergency Action Messages come at random times, many times a day."},
    {"Russian Woodpecker",
     "Duga radar",
     1000000,
     "PULSE",
     CatLegend,
     StInactive,
     SndWoodpecker,
     "Freq: hopping, about 7 to 19 MHz\n"
     "Mode: pulses, 40 kHz wide\n"
     "Origin: Soviet Duga over-the-horizon radar\n"
     "On air: July 1976 to December 1989\n\n"
     "A sharp tapping at 10 pulses per second (rarely 16 or 20) that jumped across the shortwave "
     "bands, wiping out broadcasts, ham radio and aviation channels. Estimated power: up to "
     "10 MW EIRP. The giant receiving array at Chernobyl-2 still stands in the exclusion zone. "
     "Hams even formed a 'Russian Woodpecker Hunting Club'.",
     SchedNone, 0, NULL, 0, "Off air since December 1989."},
    {"SAQ Grimeton",
     "Alexanderson",
     1720,
     "CW",
     CatLegend,
     StSpecial,
     SndSaq,
     "Freq: 17.2 kHz (very low frequency)\n"
     "Mode: CW\n"
     "Origin: Grimeton, near Varberg, Sweden\n"
     "On air: special days only\n\n"
     "The only working Alexanderson alternator in the world: a 1924 machine that makes radio "
     "waves mechanically. The station, now a UNESCO World Heritage Site, opened on 1 December "
     "1924. It goes on air for Alexanderson Day in early July (5 July in 2026) and often on "
     "Christmas Eve, starting with the loop 'VVV VVV VVV DE SAQ'." LISTEN_HF,
     SchedIrregular, 0, NULL, 0, "Alexanderson Day in early July (5 July in 2026) and often Christmas Eve. Dates are announced by the Alexander Grimeton association."},
};
#define STATION_COUNT (sizeof(stations) / sizeof(stations[0]))

static const char* const category_tags[5] = {"MRK", "NUM", "TIME", "UTIL", "LGND"};
static const char* const status_tags[4] = {"ON AIR", "ARCHIVE", "DORMANT", "EVENTS"};

/* ---------- Sons speciaux (valeurs de RadioEvent.freq) ---------- */

enum {
    KindSilence = 0,
    KindVoice = 1, // voix feminine : hauteur qui varie a chaque tick
    KindData = 2, // rafale numerique
    KindBuzz = 3, // le "buzz" rapeux d'UVB-76
    KindVoiceHigh = 4, // dernier chiffre des groupes du Poacher, dit plus haut
    KindVoiceLow = 5, // voix masculine
    KindTap = 6, // impulsion du Woodpecker
    KindJam = 7, // brouilleur "a bulles" : balayages montants
    KindTone = 16, // au-dela : frequence en Hz
};

/* ---------- File d'evenements ---------- */

static void push(RadioState* r, uint16_t freq, uint8_t vol, uint8_t ticks, char ch, const char* text) {
    if(r->q_len >= RADIO_QUEUE || ticks == 0) return;
    RadioEvent* e = &r->queue[(r->q_head + r->q_len) % RADIO_QUEUE];
    e->freq = freq;
    e->vol = vol;
    e->ticks = ticks;
    e->ch = ch;
    e->text = text;
    r->q_len++;
}

static void push_silence(RadioState* r, uint8_t ticks) {
    push(r, KindSilence, 0, ticks, 0, NULL);
}

static void push_text(RadioState* r, const char* text) {
    push(r, KindSilence, 0, 1, 0, text);
}

static void push_digit(RadioState* r, char digit, uint16_t voice) {
    push(r, voice, 70, 7, digit, NULL);
    push_silence(r, 4);
}

static void push_group(RadioState* r, uint16_t voice, bool high_last) {
    for(uint8_t i = 0; i < 5; i++) {
        push_digit(r, (char)('0' + rand() % 10), (high_last && i == 4) ? KindVoiceHigh : voice);
    }
    push(r, KindSilence, 0, 10, ' ', NULL);
}

static void push_word(RadioState* r, const char* word, uint16_t voice, uint8_t ticks) {
    push(r, voice, 70, ticks, 0, word);
    push(r, KindSilence, 0, 6, ' ', NULL);
}

/* ---------- Morse ---------- */

static const char* morse_code(char c) {
    static const char* const digits[10] = {
        "-----", ".----", "..---", "...--", "....-", ".....", "-....", "--...", "---..", "----."};
    static const char* const letters[26] = {
        ".-",   "-...", "-.-.", "-..",  ".",   "..-.", "--.",  "....", "..",
        ".---", "-.-",  ".-..", "--",   "-.",  "---",  ".--.", "--.-", ".-.",
        "...",  "-",    "..-",  "...-", ".--", "-..-", "-.--", "--.."};
    if(c >= '0' && c <= '9') return digits[c - '0'];
    if(c >= 'A' && c <= 'Z') return letters[c - 'A'];
    if(c == '/') return "-..-.";
    return NULL;
}

// Nombre d'evenements qu'un caractere Morse occupe dans la file
static uint8_t morse_events(char c) {
    const char* code = morse_code(c);
    return code ? (uint8_t)(strlen(code) * 2 + 1) : 1;
}

static void push_morse_char(RadioState* r, char c, uint8_t unit, uint16_t freq, uint8_t vol) {
    const char* code = morse_code(c);
    if(!code) {
        push(r, KindSilence, 0, unit * 4, ' ', NULL); // espace entre mots (7 unites au total)
        return;
    }
    for(; *code; code++) {
        push(r, freq, vol, *code == '.' ? unit : unit * 3, 0, NULL);
        push_silence(r, unit);
    }
    push(r, KindSilence, 0, unit * 2, c, NULL); // fin de caractere : on l'affiche
}

/* ---------- Melodies (domaine public) ---------- */

typedef struct {
    uint16_t freq;
    uint8_t ticks;
} Note;

// "The Lincolnshire Poacher", air traditionnel (vers 1776) : levee et deux premieres mesures,
// une octave plus haut pour le buzzer. Croche = 4 ticks (200 ms).
static const Note tune_poacher[] = {
    {698, 4}, // F
    {932, 8}, {932, 4}, {932, 4}, {880, 4}, {784, 4}, // Bb Bb Bb A G
    {698, 8}, {622, 4}, {587, 8}, {698, 4}, // F Eb D F
};

// "Cherry Ripe", Charles Edward Horn (1825) : premiere phrase. Croche = 5 ticks.
static const Note tune_cherry[] = {
    {494, 5}, {587, 5}, {587, 10}, // B d d
    {659, 5}, {587, 5}, {587, 10}, // e d d
    {784, 10}, {988, 8}, {880, 2}, // g b > a
    {784, 15}, {0, 5}, // g.
};

static void push_tune(RadioState* r, const Note* notes, uint8_t count) {
    for(uint8_t i = 0; i < count; i++) {
        if(notes[i].freq) {
            push(r, notes[i].freq, 80, notes[i].ticks - 1, 0, NULL);
            push_silence(r, 1);
        } else {
            push_silence(r, notes[i].ticks);
        }
    }
}

/* ---------- Generateurs : remplissent la file quand elle est vide ---------- */

static char random_digit(void) {
    return (char)('0' + rand() % 10);
}

static void gen_numbers_with_tune(RadioState* r, const Note* tune, uint8_t count, const char* title) {
    // Phases : 0 titre, 1-4 indicatif musical, 5 a 14 groupes, 15 fin
    if(r->phase == 0) {
        push_text(r, title);
        push(r, KindSilence, 0, 1, '\n', NULL);
    } else if(r->phase <= 4) {
        push_tune(r, tune, count);
        push_silence(r, 6);
    } else if(r->phase <= 14) {
        push_group(r, KindVoice, true);
    } else {
        push(r, KindSilence, 0, 30, '\n', NULL);
        r->phase = 0;
        return;
    }
    r->phase++;
}

static void gen_rhapsody(RadioState* r) {
    // Boite a musique (rendue en silence), puis "Achtung", groupes doubles, "Ende"
    static char group[6];
    if(r->phase == 0) {
        push(r, KindSilence, 0, 30, 0, "[music box] ");
        push(r, KindSilence, 0, 1, '\n', NULL);
    } else if(r->phase == 1) {
        push_word(r, "ACHTUNG", KindVoiceHigh, 14);
    } else if(r->phase <= 9) {
        for(uint8_t i = 0; i < 5; i++) group[i] = random_digit();
        group[5] = '\0';
        for(uint8_t k = 0; k < 2; k++) {
            for(uint8_t i = 0; i < 5; i++) push_digit(r, group[i], KindVoiceHigh);
            push(r, KindSilence, 0, 10, ' ', NULL);
        }
    } else if(r->phase == 10) {
        push_word(r, "ENDE", KindVoiceHigh, 10);
        push(r, KindSilence, 0, 40, '\n', NULL);
        r->phase = 0;
        return;
    }
    r->phase++;
}

static void gen_english_man(RadioState* r) {
    // ID | 2e ID x2 | nombre de groupes x2 | groupes x2 ... | 2e ID x2 | nombre x2 | 00000
    static char id[4], id2[4], group[6];
    switch(r->phase) {
    case 0:
        for(uint8_t i = 0; i < 3; i++) {
            id[i] = random_digit();
            id2[i] = random_digit();
        }
        for(uint8_t i = 0; i < 3; i++) push_digit(r, id[i], KindVoiceLow);
        push(r, KindSilence, 0, 10, ' ', NULL);
        break;
    case 1:
    case 7:
        for(uint8_t k = 0; k < 2; k++) {
            for(uint8_t i = 0; i < 3; i++) push_digit(r, id2[i], KindVoiceLow);
            push(r, KindSilence, 0, 10, ' ', NULL);
        }
        push_digit(r, '0', KindVoiceLow);
        push_digit(r, '5', KindVoiceLow);
        push(r, KindSilence, 0, 10, ' ', NULL);
        break;
    case 8:
        for(uint8_t i = 0; i < 5; i++) push_digit(r, '0', KindVoiceLow);
        push(r, KindSilence, 0, 60, '\n', NULL);
        r->phase = 0;
        return;
    default: // phases 2 a 6 : cinq groupes, chacun dit deux fois
        for(uint8_t i = 0; i < 5; i++) group[i] = random_digit();
        for(uint8_t k = 0; k < 2; k++) {
            for(uint8_t i = 0; i < 5; i++) push_digit(r, group[i], KindVoiceLow);
            push(r, KindSilence, 0, 10, ' ', NULL);
        }
        break;
    }
    r->phase++;
}

static void gen_morse_numbers(RadioState* r) {
    // Groupes de 5 chiffres : lents (~12 mots/min) puis rapides (~24 mots/min)
    uint8_t unit = r->phase < 4 ? 2 : 1;
    for(uint8_t i = 0; i < 5; i++) push_morse_char(r, random_digit(), unit, 750, 80);
    push_morse_char(r, ' ', unit, 750, 80);
    r->phase = (r->phase + 1) % 10;
    if(r->phase == 0) push(r, KindSilence, 0, 30, '\n', NULL);
}

static void gen_hm01(RadioState* r) {
    if(r->phase == 0) {
        push_word(r, "ATENCION", KindVoice, 14);
    } else if(r->phase <= 6) {
        push_group(r, KindVoice, false);
    } else if(r->phase == 7) {
        push(r, KindData, 60, 50, 0, "[DATA] ");
    } else {
        push(r, KindSilence, 0, 20, '\n', NULL);
        r->phase = 0;
        return;
    }
    r->phase++;
}

static void gen_marker(RadioState* r, uint16_t freq, uint8_t on, uint8_t off, const char* title) {
    if(r->phase == 0) {
        push_text(r, title);
        push(r, KindSilence, 0, 1, '\n', NULL);
        r->phase = 1;
    }
    push(r, freq, 90, on, 0, NULL);
    push_silence(r, off);
}

static void gen_volmet(RadioState* r) {
    // Bulletin d'exemple, donnees inventees
    static const char* const words[] = {
        "THIS", "IS", "SHANNON", "VOLMET", "\n",
        "DUBLIN", "WIND", "240", "15KT", "VIS", "9999", "FEW020", "TEMP", "12", "DEW", "08", "Q1015", "\n",
        "AMSTERDAM", "WIND", "210", "08KT", "CAVOK", "TEMP", "11", "DEW", "06", "Q1018", "\n",
        "BRUSSELS", "WIND", "230", "10KT", "SCT030", "TEMP", "10", "DEW", "07", "Q1017", "\n",
    };
    const char* word = words[r->phase];
    if(word[0] == '\n') {
        push(r, KindSilence, 0, 16, '\n', NULL);
    } else {
        push_word(r, word, KindVoice, (uint8_t)(6 + strlen(word) * 2));
    }
    r->phase = (r->phase + 1) % COUNT_OF(words);
}

static void gen_woodpecker(RadioState* r) {
    // 10 impulsions par seconde (1 tick sur 2), et un saut de frequence toutes les ~7 s
    if(r->phase == 0) {
        static char hop[16];
        r->vfo = 700000 + (uint32_t)(rand() % 1200) * 1000;
        snprintf(hop, sizeof(hop), "HOP %lu ", (unsigned long)(r->vfo / 100));
        push_text(r, hop);
    }
    for(uint8_t i = 0; i < 20; i++) {
        push(r, KindTap, 100, 1, 0, NULL);
        push_silence(r, 1);
    }
    r->phase = (r->phase + 1) % 7;
}

static void gen_cw_text(RadioState* r, const char* text, uint8_t unit, uint16_t freq) {
    // Envoie le texte caractere par caractere, tant que la file a de la place
    while(text[r->phase]) {
        char c = text[r->phase];
        if(RADIO_QUEUE - r->q_len < morse_events(c) + 1) return;
        push_morse_char(r, c, unit, freq, 85);
        r->phase++;
    }
    push(r, KindSilence, 0, 40, '\n', NULL);
    r->phase = 0;
}

static void gen_iss(RadioState* r) {
    // Ressemblance SSTV : en-tete VIS, puis lignes (top de synchro a 1200 Hz + tons d'image)
    if(r->phase == 0) {
        push_text(r, "RS0ISS SSTV PD120");
        push(r, KindSilence, 0, 1, '\n', NULL);
        push(r, 1900, 70, 6, 0, NULL);
        push(r, 1200, 70, 1, 0, NULL);
        push(r, 1900, 70, 6, 0, NULL);
    } else if(r->phase <= 48) {
        push(r, 1200, 70, 1, (r->phase % 4 == 0) ? '#' : 0, NULL);
        for(uint8_t i = 0; i < 3; i++) push(r, 1500 + rand() % 800, 70, 1, 0, NULL);
    } else {
        push(r, KindSilence, 0, 60, '\n', NULL);
        r->phase = 0;
        return;
    }
    r->phase++;
}

static void push_digits(RadioState* r, const char* digits, uint16_t voice) {
    for(; *digits; digits++) push_digit(r, *digits, voice);
    push(r, KindSilence, 0, 10, ' ', NULL);
}

static void random_digits(char* out, uint8_t count) {
    for(uint8_t i = 0; i < count; i++) out[i] = random_digit();
    out[count] = '\0';
}

// E07 / V07 ("Russian 7") : ID x3, nombre de messages, paires groupe/compte x2,
// groupes de 5 chiffres, puis 000 000.
static void gen_russian7(RadioState* r, uint16_t voice) {
    static char id[4], pair[6];
    if(r->phase == 0) {
        random_digits(id, 3);
        for(uint8_t k = 0; k < 3; k++) push_digits(r, id, voice);
    } else if(r->phase == 1) {
        push_digits(r, "1", voice);
        random_digits(pair, 3);
        pair[3] = '1';
        pair[4] = '0';
        pair[5] = '\0';
        for(uint8_t k = 0; k < 2; k++) push_digits(r, pair, voice);
        push(r, KindSilence, 0, 10, '\n', NULL);
    } else if(r->phase <= 11) {
        push_group(r, voice, false);
    } else {
        push(r, KindSilence, 0, 4, '\n', NULL);
        push_digits(r, "000", voice);
        push_digits(r, "000", voice);
        push(r, KindSilence, 0, 60, '\n', NULL);
        r->phase = 0;
        return;
    }
    r->phase++;
}

// S06 : message vide, l'ID en boucle puis 00000
static void gen_russian_man(RadioState* r) {
    static char id[4];
    if(r->phase == 0) random_digits(id, 3);
    if(r->phase < 5) {
        for(uint8_t k = 0; k < 3; k++) push_digits(r, id, KindVoiceLow);
    } else {
        push_digits(r, "00000", KindVoiceLow);
        push(r, KindSilence, 0, 60, '\n', NULL);
        r->phase = 0;
        return;
    }
    r->phase++;
}

// E11 : ID/00 (message vide), et de temps en temps un message E11a avec des groupes
static void gen_oblique(RadioState* r) {
    static char id[4], count[3];
    if(r->phase == 0) {
        random_digits(id, 3);
        r->step = !r->step;
    }
    if(r->phase < 3) {
        for(uint8_t i = 0; i < 3; i++) push_digit(r, id[i], KindVoice);
        push(r, KindVoice, 70, 9, '/', NULL);
        push_silence(r, 4);
        if(r->step) {
            push_digits(r, "00", KindVoice);
        } else {
            snprintf(count, sizeof(count), "%02u", 10u);
            push_digits(r, count, KindVoice);
        }
        push(r, KindSilence, 0, 10, '\n', NULL);
    } else if(!r->step && r->phase == 3) {
        push_word(r, "ATTENTION", KindVoice, 14);
    } else if(!r->step && r->phase <= 13) {
        push_group(r, KindVoice, false);
        if(r->phase % 2 == 1) push_silence(r, 10); // pause tous les deux groupes
    } else {
        push(r, KindSilence, 0, 60, '\n', NULL);
        r->phase = 0;
        return;
    }
    r->phase++;
}

// S11a : ID, "Cherta", compte, "Vnimanie", groupes, "Konets"
static void gen_cherta(RadioState* r) {
    static char id[4];
    if(r->phase == 0) {
        random_digits(id, 3);
        r->step = !r->step;
        push_digits(r, id, KindVoice);
        push_word(r, "CHERTA", KindVoice, 12);
        push_digits(r, r->step ? "00" : "08", KindVoice);
    } else if(r->phase == 1 && !r->step) {
        push_word(r, "VNIMANIE", KindVoice, 14);
    } else if(!r->step && r->phase <= 9) {
        push_group(r, KindVoice, false);
    } else {
        push_word(r, "KONETS", KindVoice, 12);
        push(r, KindSilence, 0, 60, '\n', NULL);
        r->phase = 0;
        return;
    }
    r->phase++;
}

// M14 : Morse, zero envoye en "T" (un seul trait)
static void gen_morse_cut(RadioState* r) {
    uint8_t unit = r->phase < 4 ? 2 : 1;
    for(uint8_t i = 0; i < 5; i++) {
        char c = random_digit();
        push_morse_char(r, c == '0' ? 'T' : c, unit, 750, 80);
    }
    push_morse_char(r, ' ', unit, 750, 80);
    r->phase = (r->phase + 1) % 10;
    if(r->phase == 0) push(r, KindSilence, 0, 30, '\n', NULL);
}

// M01 : ID de saison, 2e groupe, compte, groupes envoyes deux fois, "0 0 0"
static void gen_m01(App* app) {
    RadioState* r = &app->s.radio;
    static char head[16], group[6];
    if(r->phase == 0) {
        if(r->step == 0) {
            uint8_t second;
            int32_t year, month, day;
            cal_date(hh_now_utc(app, &second) / 1440, &year, &month, &day);
            const char* id = (month >= 11 || month <= 2) ? "197" : (month >= 5 && month <= 8) ? "025" : "463";
            char second_group[4];
            random_digits(second_group, 3);
            snprintf(head, sizeof(head), "%s %s 30 ", id, second_group);
        }
        // l'en-tete part caractere par caractere, tant que la file a de la place
        while(head[r->step]) {
            if(RADIO_QUEUE - r->q_len < 12) return;
            push_morse_char(r, head[r->step++], 1, 750, 80);
        }
        push(r, KindSilence, 0, 10, '\n', NULL);
    } else if(r->phase <= 16) {
        // phase impaire : nouveau groupe ; phase paire : le meme, repete
        if(r->phase % 2 == 1) random_digits(group, 5);
        for(uint8_t i = 0; i < 5; i++) push_morse_char(r, group[i], 1, 750, 80);
        push_morse_char(r, ' ', 1, 750, 80);
    } else {
        for(uint8_t k = 0; k < 3; k++) {
            push_morse_char(r, '0', 1, 750, 80);
            push_morse_char(r, ' ', 1, 750, 80);
        }
        push(r, KindSilence, 0, 60, '\n', NULL);
        r->phase = 0;
        r->step = 0;
        return;
    }
    r->phase++;
}

// V13 : carillon (air original), annonce du programme, groupes de 4 chiffres par paires
static const Note tune_star[] = {
    {784, 4}, {988, 4}, {1175, 8}, {988, 4}, {1319, 12}, {0, 6},
};

static void gen_new_star(RadioState* r) {
    static char prog[16], a[5], b[5];
    if(r->phase == 0) {
        push_text(r, "[CHIME]");
        push(r, KindSilence, 0, 1, '\n', NULL);
        push_tune(r, tune_star, COUNT_OF(tune_star));
    } else if(r->phase == 1) {
        snprintf(prog, sizeof(prog), "NEW STAR PROG %u", (unsigned)(1 + rand() % 5));
        push_word(r, prog, KindVoice, 30);
        push(r, KindSilence, 0, 1, '\n', NULL);
    } else if(r->phase <= 9) {
        random_digits(a, 4);
        random_digits(b, 4);
        for(uint8_t i = 0; i < 4; i++) push_digit(r, a[i], KindVoice);
        push(r, KindSilence, 0, 4, ' ', NULL);
        for(uint8_t i = 0; i < 4; i++) push_digit(r, b[i], KindVoice);
        push(r, KindSilence, 0, 12, ' ', NULL);
    } else {
        push(r, KindSilence, 0, 60, '\n', NULL);
        r->phase = 0;
        return;
    }
    r->phase++;
}

// V28 : operateurs en direct, en coreen ; voix qui changent, emetteur instable
static void gen_parrot(RadioState* r) {
    bool male = rand() % 2;
    if(r->phase == 0) {
        push_text(r, "[KOREAN, LIVE]");
        push(r, KindSilence, 0, 1, '\n', NULL);
    }
    push_text(r, male ? "M: " : "F: ");
    uint8_t words = 3 + rand() % 5;
    for(uint8_t i = 0; i < words; i++) {
        push(r, male ? KindVoiceLow : KindVoice, 55 + rand() % 30, 4 + rand() % 8, '.', NULL);
        push_silence(r, 1 + rand() % 3);
    }
    push(r, KindSilence, 0, 10 + rand() % 20, '\n', NULL);
    r->phase = (r->phase + 1) % 8;
}

// V32 : "tavajjoh" x3, groupes de 5 chiffres, et le brouilleur a bulles par-dessus
static void gen_farsi(RadioState* r) {
    if(r->phase == 0) {
        for(uint8_t k = 0; k < 3; k++) push_word(r, "TAVAJJOH", KindVoiceLow, 14);
        push(r, KindSilence, 0, 1, '\n', NULL);
    } else if(r->phase <= 9) {
        if(r->phase % 3 == 0) push(r, KindJam, 80, 24, 0, "~JAM~ ");
        push_group(r, KindVoiceLow, false);
    } else {
        push(r, KindJam, 80, 40, 0, "~JAM~");
        push(r, KindSilence, 0, 30, '\n', NULL);
        r->phase = 0;
        return;
    }
    r->phase++;
}

// V02a : "Atencion", trois en-tetes de 5 chiffres, puis les groupes
static void gen_atencion(RadioState* r) {
    if(r->phase == 0) {
        push_word(r, "ATENCION", KindVoice, 14);
    } else if(r->phase <= 3) {
        push_group(r, KindVoice, false);
        if(r->phase == 3) push(r, KindSilence, 0, 10, '\n', NULL);
    } else if(r->phase <= 11) {
        push_group(r, KindVoice, false);
    } else {
        push_word(r, "FINAL", KindVoice, 10);
        push(r, KindSilence, 0, 60, '\n', NULL);
        r->phase = 0;
        return;
    }
    r->phase++;
}

// E10 : tout en alphabet OTAN (on affiche les lettres) : ID x3, compte x2, groupes de 5
static void gen_nato(RadioState* r) {
    static const char* const ids[] = {"ART", "EZI", "FTJ", "JSR", "PCD", "ULX", "YHF"};
    static const char* id;
    if(r->phase == 0) {
        id = ids[rand() % COUNT_OF(ids)];
        for(uint8_t k = 0; k < 3; k++) push_digits(r, id, KindVoice);
        push(r, KindSilence, 0, 1, '\n', NULL);
    } else if(r->phase == 1) {
        for(uint8_t k = 0; k < 2; k++) push_digits(r, "08", KindVoice);
        push(r, KindSilence, 0, 1, '\n', NULL);
    } else if(r->phase <= 9) {
        for(uint8_t i = 0; i < 5; i++) push_digit(r, (char)('A' + rand() % 26), KindVoice);
        push(r, KindSilence, 0, 10, ' ', NULL);
    } else {
        push(r, KindSilence, 0, 60, '\n', NULL);
        r->phase = 0;
        return;
    }
    r->phase++;
}

// HFGCS : EAM (preambule x2, "stand by", ~30 caracteres) ou interruption Skyking.
// Contenus inventes pour la simulation.
static void gen_eam(RadioState* r) {
    static const char alnum[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ234567";
    static char pre[7], buf[8];
    static const char* const words[] = {"ANVIL", "COPPER", "GRANITE", "HARBOR", "LANTERN", "TIMBER"};
    if(r->phase == 0) {
        r->step = (uint16_t)(rand() % 3 == 0); // 1 fois sur 3 : Skyking
        for(uint8_t i = 0; i < 6; i++) pre[i] = alnum[rand() % 32];
        pre[6] = '\0';
        if(r->step) {
            push_word(r, "SKYKING", KindVoiceLow, 12);
            push_word(r, "SKYKING", KindVoiceLow, 12);
            push_word(r, "DO NOT ANSWER", KindVoiceLow, 20);
            push(r, KindSilence, 0, 1, '\n', NULL);
        } else {
            for(uint8_t k = 0; k < 2; k++) push_digits(r, pre, KindVoiceLow);
            push(r, KindSilence, 0, 1, '\n', NULL);
        }
    } else if(r->step) {
        if(r->phase == 1) {
            push_word(r, words[rand() % COUNT_OF(words)], KindVoiceLow, 12);
            snprintf(buf, sizeof(buf), "TIME %02u", (unsigned)(rand() % 60));
            push_word(r, buf, KindVoiceLow, 14);
            push(r, KindSilence, 0, 1, '\n', NULL);
        } else {
            for(uint8_t i = 0; i < 2; i++) buf[i] = alnum[rand() % 26];
            buf[2] = '\0';
            push_word(r, "AUTH", KindVoiceLow, 8);
            push_digits(r, buf, KindVoiceLow);
            push(r, KindSilence, 0, 80, '\n', NULL);
            r->phase = 0;
            return;
        }
    } else if(r->phase == 1) {
        push_word(r, "STAND BY", KindVoiceLow, 14);
        push_word(r, "MESSAGE FOLLOWS", KindVoiceLow, 20);
        push(r, KindSilence, 0, 1, '\n', NULL);
    } else if(r->phase <= 7) {
        for(uint8_t i = 0; i < 5; i++) buf[i] = alnum[rand() % 32];
        buf[5] = '\0';
        push_digits(r, buf, KindVoiceLow);
    } else {
        push(r, KindSilence, 0, 80, '\n', NULL);
        r->phase = 0;
        return;
    }
    r->phase++;
}

static void generate(App* app) {
    RadioState* r = &app->s.radio;
    switch(stations[r->list[r->pos]].sound) {
    case SndBuzzer:
        gen_marker(r, KindBuzz, 24, 24, "MARKER: BUZZ ~25/MIN");
        break;
    case SndPip:
        gen_marker(r, 1000, 2, 22, "MARKER: PIP ~50/MIN");
        break;
    case SndSqueaky:
        gen_marker(r, 450, 3, 17, "MARKER: LOW PIP");
        break;
    case SndPoacher:
        gen_numbers_with_tune(r, tune_poacher, COUNT_OF(tune_poacher), "[POACHER TUNE]");
        break;
    case SndCherry:
        gen_numbers_with_tune(r, tune_cherry, COUNT_OF(tune_cherry), "[CHERRY RIPE TUNE]");
        break;
    case SndRhapsody:
        gen_rhapsody(r);
        break;
    case SndEnglishMan:
        gen_english_man(r);
        break;
    case SndMorseNumbers:
        gen_morse_numbers(r);
        break;
    case SndHm01:
        gen_hm01(r);
        break;
    case SndVolmet:
        gen_volmet(r);
        break;
    case SndWoodpecker:
        gen_woodpecker(r);
        break;
    case SndSaq:
        gen_cw_text(r, "VVV VVV VVV DE SAQ ", 2, 700);
        break;
    case SndIss:
        gen_iss(r);
        break;
    case SndRussian7Male:
        gen_russian7(r, KindVoiceLow);
        break;
    case SndRussian7Female:
        gen_russian7(r, KindVoice);
        break;
    case SndRussianMan:
        gen_russian_man(r);
        break;
    case SndOblique:
        gen_oblique(r);
        break;
    case SndCherta:
        gen_cherta(r);
        break;
    case SndMorseCut:
        gen_morse_cut(r);
        break;
    case SndNewStar:
        gen_new_star(r);
        break;
    case SndParrot:
        gen_parrot(r);
        break;
    case SndFarsi:
        gen_farsi(r);
        break;
    case SndAtencion:
        gen_atencion(r);
        break;
    case SndNato:
        gen_nato(r);
        break;
    case SndEam:
        gen_eam(r);
        break;
    case SndM01:
        gen_m01(app);
        break;
    default:
        push_silence(r, 20);
        break;
    }
}

/* ---------- Ecriture dans le decodeur ---------- */

// group_wrap : un groupe (chiffres ou lettres) qui ne tient plus sur la ligne passe a la suivante
static void put_char(App* app, char c, bool group_wrap) {
    Term* term = &app->term;
    if(c == '\n') {
        if(term->col) term_newline(term);
        return;
    }
    if(c == ' ' && term->col == 0) return;
    // Un groupe de chiffres qui commence pres de la fin de ligne passe a la ligne suivante
    bool alnum = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z');
    bool group_start = alnum && (term->col == 0 || term->line[term->row][term->col - 1] == ' ');
    if(term->col >= TERM_COLS || (group_wrap && group_start && term->col + 5 > TERM_COLS)) term_newline(term);
    term_putc(term, c);
}

static void print_char(App* app, char c) {
    put_char(app, c, true);
}

static void print_text(App* app, const char* text) {
    Term* term = &app->term;
    size_t len = strlen(text);
    if(term->col && term->col + len > TERM_COLS) term_newline(term);
    while(*text) put_char(app, *text++, false);
}

/* ---------- Stations en temps reel ---------- */

// Code DCF77 emis pendant la minute UTC `utc_min` : il annonce l'heure legale allemande
// (CET / CEST) de la minute suivante.
static void dcf77_build(RadioState* r, int32_t utc_min) {
    int32_t next = utc_min + 1;
    int32_t offset = zone_offset_at(ZONE_BRUSSELS, next); // meme heure legale que l'Allemagne
    int32_t local = next + offset;
    int32_t days = local / 1440;
    int32_t year, month, day;
    cal_date(days, &year, &month, &day);
    int32_t values[6] = {
        (local % 1440) % 60, (local % 1440) / 60, day, cal_weekday(days) + 1, month, year % 100};
    static const uint8_t starts[6] = {21, 29, 36, 42, 45, 50};
    static const uint8_t widths[6] = {7, 6, 6, 3, 5, 8};

    memset(r->bits, 0, sizeof(r->bits));
    r->bits[17] = offset == 120; // Z1 : heure d'ete
    r->bits[18] = offset == 60; // Z2 : heure d'hiver
    r->bits[20] = 1; // debut du code horaire
    for(uint8_t f = 0; f < 6; f++) {
        // BCD, bit de poids faible en premier : unites sur 4 bits, puis dizaines
        int32_t bcd = (values[f] / 10) << 4 | (values[f] % 10);
        for(uint8_t b = 0; b < widths[f]; b++) r->bits[starts[f] + b] = (bcd >> b) & 1;
    }
    // Parites paires : minutes (21-27), heures (29-34), date (36-57)
    uint8_t p;
    p = 0;
    for(uint8_t i = 21; i <= 27; i++) p ^= r->bits[i];
    r->bits[28] = p;
    p = 0;
    for(uint8_t i = 29; i <= 34; i++) p ^= r->bits[i];
    r->bits[35] = p;
    p = 0;
    for(uint8_t i = 36; i <= 57; i++) p ^= r->bits[i];
    r->bits[58] = p;
    r->code_minute = utc_min;
}

typedef struct {
    const char* call;
    const char* where;
    bool on_air;
} Beacon;

static const Beacon beacons[18] = {
    {"4U1UN", "United Nations", true},
    {"VE8AT", "Canada", true},
    {"W6WX", "United States", true},
    {"KH6RS", "Hawaii", true},
    {"ZL6B", "New Zealand", true},
    {"VK6RBP", "Australia", true},
    {"JA2IGY", "Japan", true},
    {"RR9O", "Russia", true},
    {"VR2B", "Hong Kong", false},
    {"4S7B", "Sri Lanka", true},
    {"ZS6DN", "South Africa", true},
    {"5Z4B", "Kenya", false},
    {"4X6TU", "Israel", true},
    {"OH2B", "Finland", true},
    {"CS3B", "Madeira", true},
    {"LU4AA", "Argentina", true},
    {"OA4B", "Peru", true},
    {"YV5B", "Venezuela", false},
};

// Chronologie des 10 s d'une balise : indicatif a ~22 mots/min (1 unite = 1 tick), puis
// quatre traits d'une seconde a 100 W, 10 W, 1 W et 0,1 W (volume decroissant).
static void beacon_build(RadioState* r, uint8_t slot) {
    memset(r->timeline, 0, sizeof(r->timeline));
    if(!beacons[slot].on_air) return;
    uint16_t t = 0;
    for(const char* c = beacons[slot].call; *c; c++) {
        for(const char* e = morse_code(*c); e && *e; e++) {
            uint8_t len = *e == '.' ? 1 : 3;
            for(uint8_t i = 0; i < len && t < 200; i++) r->timeline[t++] = 100;
            t++;
        }
        t += 2;
    }
    static const uint8_t power[4] = {100, 45, 20, 8};
    t += 3;
    for(uint8_t d = 0; d < 4; d++) {
        for(uint8_t i = 0; i < 19 && t < 200; i++) r->timeline[t++] = power[d];
        t++;
    }
}

static int32_t beacon_cycle_ms(RadioState* r, int32_t utc_min, uint8_t second) {
    return ((utc_min % 3) * 60 + second) * 1000 + r->sec_ticks * HH_TICK_MS;
}

static void realtime_tick(App* app, const Station* st, int32_t utc_min, uint8_t second) {
    RadioState* r = &app->s.radio;
    uint32_t ms = r->sec_ticks * HH_TICK_MS;
    r->out_kind = KindSilence;

    if(st->sound == SndDcf77) {
        if(r->code_minute != utc_min) dcf77_build(r, utc_min);
        if(second != 59 && ms < (r->bits[second] ? 200u : 100u)) {
            r->out_kind = KindTone;
            r->out_freq = 1000;
            r->out_vol = 70;
        }
    } else if(st->sound == SndWwv) {
        uint32_t minute = (uint32_t)utc_min % 60;
        if(second == 0 && ms < 800) {
            r->out_kind = KindTone;
            r->out_freq = minute == 0 ? 1500 : 1000;
            r->out_vol = 90;
        } else if(second != 29 && second != 59 && ms < HH_TICK_MS) {
            r->out_kind = KindTone;
            r->out_freq = 1000;
            r->out_vol = 60;
        } else if(second >= 52 && second <= 54) {
            r->out_kind = KindVoiceLow;
            r->out_vol = 70;
            if(second == 52 && r->sec_ticks == 2) {
                static char line[48];
                int32_t next = utc_min + 1;
                snprintf(
                    line,
                    sizeof(line),
                    "AT THE TONE %02ldH%02ldM UTC",
                    (long)((next / 60) % 24),
                    (long)(next % 60));
                print_char(app, '\n');
                print_text(app, line);
            }
        }
    } else if(st->sound == SndChu) {
        // CHU : 300 ms par seconde ; rien a la seconde 29 ni de 51 a 59 (annonce vocale) ;
        // 0,5 s a la minute, 1 s a l'heure puis 9 s de silence ; code FSK de 31 a 39.
        bool hour = (utc_min % 60) == 0;
        uint32_t len = 300;
        if(second == 0) {
            len = hour ? 1000 : 500;
        } else if(second == 29 || second >= 51 || (hour && second <= 9)) {
            len = 0;
        } else if(second >= 31 && second <= 39) {
            len = 10;
            if(ms >= HH_TICK_MS && ms < 550) {
                r->out_kind = KindData;
                r->out_vol = 45;
            }
        }
        if(ms < (len < HH_TICK_MS && len ? HH_TICK_MS : len)) {
            r->out_kind = KindTone;
            r->out_freq = 1000;
            r->out_vol = second == 0 ? 90 : 65;
        }
        if(second >= 51 && second <= 58 && (r->sec_ticks % 10) < 7) {
            r->out_kind = second < 55 ? KindVoiceLow : KindVoice; // francais, puis anglais
            r->out_vol = 70;
            if(second == 51 && r->sec_ticks == 1) {
                static char line[32];
                int32_t next = utc_min + 1;
                snprintf(
                    line,
                    sizeof(line),
                    "CHU CANADA %02ldH%02ld UTC",
                    (long)((next / 60) % 24),
                    (long)(next % 60));
                print_char(app, '\n');
                print_text(app, line);
            }
        }
    } else if(st->sound == SndBeacon) {
        int32_t cycle = beacon_cycle_ms(r, utc_min, second);
        int8_t slot = (int8_t)(cycle / 10000);
        if(slot != r->slot) {
            r->slot = slot;
            beacon_build(r, (uint8_t)slot);
            print_char(app, '\n');
            print_text(app, beacons[slot].call);
            print_char(app, ' ');
            print_text(app, beacons[slot].on_air ? beacons[slot].where : "(off air)");
        }
        uint8_t level = r->timeline[(cycle % 10000) / HH_TICK_MS];
        if(level) {
            r->out_kind = KindTone;
            r->out_freq = 800;
            r->out_vol = level;
        }
    }
}

static bool is_realtime(const Station* st) {
    return st->sound == SndDcf77 || st->sound == SndWwv || st->sound == SndChu || st->sound == SndBeacon;
}

/* ---------- Horaires ---------- */

static const char* const day_names[7] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};

typedef struct {
    bool found;
    bool on_air;
    int32_t start; // minutes UTC depuis 1970
    uint16_t khz;
} NextTx;

// Emission en cours, sinon la prochaine (recherche sur 8 jours)
static void sched_next(const Station* st, int32_t now, NextTx* out) {
    memset(out, 0, sizeof(*out));
    if(st->sched != SchedSlots) return;
    int32_t today = now / 1440;
    for(uint8_t i = 0; i < st->slot_count; i++) {
        const Slot* slot = &st->slots[i];
        for(int32_t d = -1; d <= 7; d++) {
            int32_t day = today + d;
            if(!(slot->days & (1 << cal_weekday(day)))) continue;
            for(uint8_t k = 0; k < 3; k++) {
                if(!slot->khz[k]) continue;
                int32_t start = day * 1440 + slot->minute + k * 20;
                if(now >= start && now < start + st->duration) {
                    out->found = true;
                    out->on_air = true;
                    out->start = start;
                    out->khz = slot->khz[k];
                    return;
                }
                if(start > now && (!out->found || start < out->start)) {
                    out->found = true;
                    out->start = start;
                    out->khz = slot->khz[k];
                }
            }
        }
    }
}

static void format_delay(char* out, size_t size, int32_t minutes) {
    if(minutes < 60) {
        snprintf(out, size, "%ldmin", (long)minutes);
    } else if(minutes < 1440) {
        snprintf(out, size, "%ldh%02ld", (long)(minutes / 60), (long)(minutes % 60));
    } else {
        snprintf(out, size, "%ldd %ldh", (long)(minutes / 1440), (long)(minutes % 1440 / 60));
    }
}

// Etiquette d'etat : emission en cours, prochaine emission, ou etat general
static const char* status_text(App* app, const Station* st, char* buf, size_t size) {
    if(st->sched == SchedSlots) {
        uint8_t second;
        int32_t now = hh_now_utc(app, &second);
        NextTx next;
        sched_next(st, now, &next);
        if(next.on_air) return "TX NOW";
        if(next.found) {
            int32_t delta = next.start - now;
            if(delta < 1440) {
                char delay[24];
                format_delay(delay, sizeof(delay), delta);
                snprintf(buf, size, "IN %s", delay);
                for(char* c = buf; *c; c++) {
                    if(*c >= 'a' && *c <= 'z') *c -= 32;
                }
            } else {
                int32_t local = next.start + zone_offset_at(app->zone_home, next.start);
                snprintf(buf, size, "NEXT %s", day_names[cal_weekday(local / 1440)]);
                for(char* c = buf + 5; *c; c++) {
                    if(*c >= 'a' && *c <= 'z') *c -= 32;
                }
            }
            return buf;
        }
    }
    if(st->sched == SchedIrregular && st->status == StActive) return "IRREG";
    return status_tags[st->status];
}

// Frequence a afficher au demarrage : celle de l'emission en cours ou de la prochaine
static uint32_t station_freq(App* app, const Station* st) {
    if(st->sched == SchedSlots) {
        uint8_t second;
        NextTx next;
        sched_next(st, hh_now_utc(app, &second), &next);
        if(next.found) return (uint32_t)next.khz * 100;
    }
    return st->freq;
}

static void format_days(char* out, size_t size, uint8_t days) {
    static const char* const short_names[7] = {"Mo", "Tu", "We", "Th", "Fr", "Sa", "Su"};
    if(days == DAILY) {
        snprintf(out, size, "Daily");
    } else if(days == WEEKDAYS) {
        snprintf(out, size, "Mo-Fr");
    } else {
        out[0] = '\0';
        for(uint8_t d = 0; d < 7; d++) {
            if(!(days & (1 << d))) continue;
            size_t len = strlen(out);
            snprintf(out + len, size - len, "%s%s", len ? " " : "", short_names[d]);
        }
    }
}

// Texte de la vue horaires (lignes separees par \n ; les \t marquent les colonnes)
static void build_schedule(App* app, const Station* st, char* out, size_t size) {
    uint8_t second;
    int32_t now = hh_now_utc(app, &second);
    int32_t offset = zone_offset_at(app->zone_home, now);
    const char* zone = zone_get(app->zone_home)->name;
    size_t n = 0;
#define OUT(...) \
    if(n < size) n += snprintf(out + n, size - n, __VA_ARGS__)

    if(st->sched == SchedSlots) {
        NextTx next;
        sched_next(st, now, &next);
        int32_t local = next.start + zone_offset_at(app->zone_home, next.start);
        if(next.on_air) {
            OUT("ON AIR NOW on %u kHz\nSince %02ld:%02ld UTC\n= %02ld:%02ld %s\n",
                (unsigned)next.khz,
                (long)(next.start % 1440 / 60),
                (long)(next.start % 60),
                (long)(local % 1440 / 60),
                (long)(local % 60),
                zone);
        } else if(next.found) {
            char delay[24];
            format_delay(delay, sizeof(delay), next.start - now);
            OUT("NEXT %s %02ld:%02ld UTC\n= %s %02ld:%02ld %s\nin %s on %u kHz\n",
                day_names[cal_weekday(next.start / 1440)],
                (long)(next.start % 1440 / 60),
                (long)(next.start % 60),
                day_names[cal_weekday(local / 1440)],
                (long)(local % 1440 / 60),
                (long)(local % 60),
                zone,
                delay,
                (unsigned)next.khz);
        }
        OUT("Days\tUTC\tLocal\tkHz\n");
        for(uint8_t i = 0; i < st->slot_count; i++) {
            const Slot* slot = &st->slots[i];
            char days[16];
            format_days(days, sizeof(days), slot->days);
            for(uint8_t k = 0; k < 3; k++) {
                if(!slot->khz[k]) continue;
                int32_t utc = slot->minute + k * 20;
                int32_t loc = utc + offset;
                int32_t shift = loc < 0 ? -1 : loc >= 1440 ? 1 : 0;
                loc = (loc + 1440) % 1440;
                OUT("%s\t%02ld:%02ld\t%02ld:%02ld%s\t%u\n",
                    k ? "" : days,
                    (long)(utc / 60),
                    (long)(utc % 60),
                    (long)(loc / 60),
                    (long)(loc % 60),
                    shift > 0 ? "+1" : shift < 0 ? "-1" : "",
                    (unsigned)slot->khz[k]);
            }
        }
        OUT("Each broadcast lasts about %u min. Days and times are UTC, as logged in October 2026 "
            "(Numbers & Oddities #349). Frequencies change often.\n",
            (unsigned)st->duration);
    } else if(st->sched == Sched247) {
        OUT("ON AIR 24/7\n");
    } else if(st->sched == SchedIrregular) {
        OUT("NO FIXED SCHEDULE\n");
    } else {
        OUT(st->status == StDormant ? "DORMANT\n" : "OFF AIR\n");
    }
    if(st->note) OUT("%s\n", st->note);
#undef OUT
}

/* ---------- Changement de station ---------- */

static void station_start(App* app, bool animate) {
    RadioState* r = &app->s.radio;
    const Station* st = &stations[r->list[r->pos]];
    r->q_len = 0;
    r->q_head = 0;
    r->cur_left = 0;
    r->phase = 0;
    r->step = 0;
    r->slot = -1;
    r->code_minute = -1;
    r->scroll = 0;
    term_clear(&app->term);
    r->vfo_from = r->vfo;
    r->vfo = station_freq(app, st);
    r->tuning = animate ? 12 : 0;
}

void radio_enter(App* app) {
    RadioState* r = &app->s.radio;
    int8_t category = (int8_t)(app->mode - ModeRadioMarkers); // -1 = toutes les stations
    r->count = 0;
    for(uint8_t i = 0; i < STATION_COUNT; i++) {
        if(category < 0 || stations[i].cat == (uint8_t)category) r->list[r->count++] = (uint8_t)i;
    }
    r->vfo = 300000 + (uint32_t)(rand() % 2000) * 1000;
    station_start(app, true);
}

/* ---------- Tick ---------- */

static uint16_t kind_to_freq(uint8_t kind, uint16_t freq, uint32_t ticks) {
    switch(kind) {
    case KindVoice:
        return 300 + rand() % 220;
    case KindVoiceHigh:
        return 450 + rand() % 200;
    case KindVoiceLow:
        return 180 + rand() % 140;
    case KindData:
        return 800 + rand() % 1800;
    case KindBuzz:
        return (ticks % 2) ? 190 : 230;
    case KindTap:
        return 300 + rand() % 600;
    case KindJam:
        return 450 + (ticks % 4) * 250 + rand() % 80;
    default:
        return freq;
    }
}

static void update_display_buffers(RadioState* r, const Station* st) {
    bool on = r->out_kind != KindSilence;

    // S-metre : monte vite, redescend doucement
    uint8_t target = on ? (uint8_t)(30 + r->out_vol / 4) : (uint8_t)(4 + rand() % 6);
    if(target > r->smeter) {
        r->smeter = target;
    } else if(r->smeter > target) {
        r->smeter -= (r->smeter - target + 3) / 4;
    }

    // Enveloppe pour le decodeur
    memmove(r->env, r->env + 1, HH_W - 1);
    r->env[HH_W - 1] = on ? (uint8_t)(2 + r->out_vol / 10) : (uint8_t)(rand() % 2);

    // Waterfall : nouvelle ligne de bruit en haut, signal selon le mode
    memmove(r->wf[1], r->wf[0], (RADIO_WF_H - 1) * (HH_W / 8));
    memset(r->wf[0], 0, HH_W / 8);
    for(uint8_t i = 0; i < 6; i++) {
        uint8_t x = rand() % HH_W;
        r->wf[0][x >> 3] |= (uint8_t)(1 << (x & 7));
    }
    if(!on || r->tuning) return;
    int32_t from = 63, to = 64;
    bool voice = r->out_kind == KindVoice || r->out_kind == KindVoiceHigh || r->out_kind == KindVoiceLow;
    if(st->mode[0] == 'U' && voice) {
        from = 66;
        to = 80;
    } else if(st->mode[0] == 'A' && (voice || r->out_kind == KindData)) {
        from = 54;
        to = 74;
    } else if(st->mode[0] == 'F') {
        from = 50;
        to = 78;
    } else if(r->out_kind == KindData || r->out_kind == KindTap || r->out_kind == KindJam) {
        from = 44;
        to = 84;
    }
    for(int32_t x = from; x <= to; x++) {
        if(from == 63 || rand() % 3) r->wf[0][x >> 3] |= (uint8_t)(1 << (x & 7));
    }
}

void radio_tick(App* app) {
    RadioState* r = &app->s.radio;
    const Station* st = &stations[r->list[r->pos]];
    uint8_t second;
    int32_t utc_min = hh_now_utc(app, &second);

    if(second != r->last_sec) {
        r->last_sec = second;
        r->sec_ticks = 0;
        // Les stations a grille changent de frequence entre deux emissions
        if(second == 0 && st->sched == SchedSlots && !r->tuning) {
            uint32_t target = station_freq(app, st);
            if(target != r->vfo) {
                r->vfo_from = r->vfo;
                r->vfo = target;
                r->tuning = 12;
            }
        }
    } else if(r->sec_ticks < 19) {
        r->sec_ticks++;
    }

    if(r->tuning) {
        // Changement de frequence : le VFO defile, souffle dans le haut-parleur
        r->tuning--;
        r->out_kind = KindData;
        r->out_vol = 15;
        r->out_freq = 0;
        update_display_buffers(r, st);
        if(!r->muted) hh_tone(app, 1500.0f + rand() % 2500, 0.08f);
        return;
    }

    if(is_realtime(st)) {
        realtime_tick(app, st, utc_min, second);
    } else {
        if(!r->cur_left) {
            if(!r->q_len) generate(app);
            if(r->q_len) {
                r->cur = r->queue[r->q_head];
                r->q_head = (r->q_head + 1) % RADIO_QUEUE;
                r->q_len--;
                r->cur_left = r->cur.ticks;
                if(r->cur.text) print_text(app, r->cur.text);
                if(r->cur.ch) print_char(app, r->cur.ch);
            }
        }
        if(r->cur_left) {
            r->cur_left--;
            r->out_kind = r->cur.freq >= KindTone ? KindTone : (uint8_t)r->cur.freq;
            r->out_freq = r->cur.freq;
            r->out_vol = r->cur.vol;
        } else {
            r->out_kind = KindSilence;
        }
    }

    update_display_buffers(r, st);

    if(r->muted || r->out_kind == KindSilence) {
        hh_tone(app, 0, 0);
    } else {
        uint16_t freq = kind_to_freq(r->out_kind, r->out_freq, app->ticks);
        hh_tone(app, (float)freq, r->out_vol / 100.0f);
    }
}

/* ---------- Affichage ---------- */

static void format_freq(char* out, size_t size, uint32_t freq, const char** unit) {
    if(freq >= 3000000) {
        snprintf(out, size, "%lu.%03lu", (unsigned long)(freq / 100000), (unsigned long)(freq / 100 % 1000));
        *unit = "MHz";
    } else {
        snprintf(out, size, "%lu.%02lu", (unsigned long)(freq / 100), (unsigned long)(freq % 100));
        *unit = "kHz";
    }
}

static void format_band(char* out, size_t size, uint32_t freq) {
    uint32_t khz = freq / 100;
    const char* band = khz < 30 ? "VLF" : khz < 300 ? "LF" : khz < 3000 ? "MF" : khz < 30000 ? "HF" : "VHF";
    uint32_t meters = 29979246u / (freq ? freq : 1); // longueur d'onde
    if(meters >= 1000) {
        snprintf(out, size, "%s %lukm", band, (unsigned long)((meters + 500) / 1000));
    } else {
        snprintf(out, size, "%s %lum", band, (unsigned long)meters);
    }
}

// Etiquette en negatif ; renvoie sa largeur
static int32_t tag(Canvas* canvas, App* app, int32_t x, int32_t y, const char* text, bool right) {
    canvas_set_font(canvas, FontBatteryPercent);
    int32_t w = canvas_string_width(canvas, text) + 3;
    if(right) x -= w;
    hh_fg(canvas, app);
    canvas_draw_box(canvas, x, y, w, 8);
    hh_bg(canvas, app);
    canvas_draw_str(canvas, x + 2, y + 7, text);
    hh_fg(canvas, app);
    return w;
}

static void draw_receiver(Canvas* canvas, App* app, const Station* st) {
    RadioState* r = &app->s.radio;
    char buf[32], band[16];
    const char* unit;

    // Ligne du haut : categorie, position, etat
    tag(canvas, app, 0, 0, category_tags[st->cat], false);
    canvas_set_font(canvas, FontBatteryPercent);
    snprintf(buf, sizeof(buf), "%u/%u", (unsigned)(r->pos + 1), (unsigned)r->count);
    canvas_draw_str(canvas, 24, 7, buf);
    int32_t band_x = 24 + canvas_string_width(canvas, buf) + 5;
    char status[40];
    int32_t status_x = HH_W - tag(canvas, app, HH_W, 0, status_text(app, st, status, sizeof(status)), true);

    // VFO : frequence en gros chiffres
    uint32_t vfo = r->vfo;
    if(r->tuning) {
        int64_t span = (int64_t)r->vfo - (int64_t)r->vfo_from;
        vfo = (uint32_t)((int64_t)r->vfo_from + span * (12 - r->tuning) / 12);
    }
    format_freq(buf, sizeof(buf), vfo, &unit);
    canvas_set_font(canvas, FontBigNumbers);
    canvas_draw_str_aligned(canvas, 103, 28, AlignRight, AlignBottom, buf);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 106, 28, unit);
    format_band(band, sizeof(band), vfo);
    canvas_set_font(canvas, FontBatteryPercent);
    if(band_x + canvas_string_width(canvas, band) + 2 <= status_x) canvas_draw_str(canvas, band_x, 7, band);

    // S-metre
    canvas_draw_str(canvas, 0, 37, "S");
    canvas_draw_frame(canvas, 6, 31, 92, 7);
    for(int32_t i = 1; i < 10; i++) canvas_draw_dot(canvas, 6 + i * 6, 38); // S1..S9
    hh_box(canvas, 8, 33, r->smeter * 88 / 60, 3);
    uint8_t s = r->smeter / 6;
    if(r->muted || !app->sound) {
        snprintf(buf, sizeof(buf), "MUTE");
    } else if(s > 9) {
        snprintf(buf, sizeof(buf), "S9+%u", (unsigned)((r->smeter - 54) * 10 / 6 + 10));
    } else {
        snprintf(buf, sizeof(buf), "S%u", (unsigned)s);
    }
    canvas_draw_str_aligned(canvas, 127, 37, AlignRight, AlignBottom, buf);

    // Mode et nom
    int32_t name_x = tag(canvas, app, 0, 40, st->mode, false) + 4;
    canvas_set_font(canvas, FontSecondary);
    snprintf(buf, sizeof(buf), "%s  %s", st->name, st->nick);
    if(canvas_string_width(canvas, buf) > HH_W - name_x) snprintf(buf, sizeof(buf), "%s", st->name);
    canvas_draw_str(canvas, name_x, 47, buf);

    // Waterfall
    canvas_set_bitmap_mode(canvas, true);
    for(uint8_t row = 0; row < RADIO_WF_H; row++) {
        canvas_draw_xbm(canvas, 0, 50 + row, HH_W, 1, r->wf[row]);
    }
    canvas_set_bitmap_mode(canvas, false);
}

static void draw_dcf77(Canvas* canvas, App* app) {
    RadioState* r = &app->s.radio;
    static const char* const labels[] = {"MIN", "H", "D", "W", "MO", "Y"};
    static const uint8_t marks[] = {21, 29, 36, 42, 45, 50};
    static const uint8_t starts[] = {21, 29, 36, 42, 45, 50};
    char buf[40];

    // 59 bits sur deux lignes : plein = 1, creux = 0, point = pas encore recu
    canvas_set_font(canvas, FontBatteryPercent);
    for(uint8_t i = 0; i < 59; i++) {
        int32_t x = 4 + (i % 30) * 4;
        int32_t y = i < 30 ? 20 : 36;
        if(i < r->last_sec) {
            if(r->bits[i]) {
                canvas_draw_box(canvas, x, y, 3, 6);
            } else {
                canvas_draw_frame(canvas, x, y, 3, 6);
            }
        } else {
            canvas_draw_dot(canvas, x + 1, y + 5);
        }
        if(i == r->last_sec) canvas_draw_line(canvas, x, y + 7, x + 2, y + 7);
    }
    for(uint8_t f = 0; f < COUNT_OF(marks); f++) {
        uint8_t i = marks[f];
        canvas_draw_str(canvas, 4 + (i % 30) * 4, i < 30 ? 19 : 35, labels[f]);
    }

    // Valeurs codees (heure legale allemande de la minute suivante)
    int32_t v[6];
    static const uint8_t widths[] = {7, 6, 6, 3, 5, 8};
    for(uint8_t f = 0; f < 6; f++) {
        int32_t raw = 0;
        for(uint8_t b = 0; b < widths[f]; b++) raw |= r->bits[starts[f] + b] << b;
        v[f] = (raw >> 4) * 10 + (raw & 0x0F);
    }
    static const char* const wd[8] = {"?", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
    snprintf(
        buf,
        sizeof(buf),
        "Next: %s %02ld.%02ld.%02ld %02ld:%02ld %s",
        wd[v[3] & 7],
        (long)v[2],
        (long)v[4],
        (long)v[5],
        (long)v[1],
        (long)v[0],
        r->bits[17] ? "CEST" : "CET");
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 2, 54, buf);
    snprintf(
        buf,
        sizeof(buf),
        "Second %02u: %s",
        (unsigned)r->last_sec,
        r->last_sec == 59 ? "no mark" : (r->bits[r->last_sec % 60] ? "200 ms = 1" : "100 ms = 0"));
    canvas_draw_str(canvas, 2, 63, buf);
}

static void draw_wwv(Canvas* canvas, App* app) {
    uint8_t second;
    char buf[24];
    int32_t utc = hh_now_utc(app, &second);
    snprintf(buf, sizeof(buf), "%02ld:%02ld:%02u", (long)((utc / 60) % 24), (long)(utc % 60), (unsigned)second);
    canvas_set_font(canvas, FontBigNumbers);
    canvas_draw_str_aligned(canvas, 64, 43, AlignCenter, AlignBottom, buf);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(canvas, 64, 52, AlignCenter, AlignBottom, "UTC");
    canvas_set_font(canvas, FontKeyboard);
    const Term* term = &app->term;
    canvas_draw_str(canvas, 1, 63, term->line[term->col ? term->row : (term->row ? term->row - 1 : 0)]);
}

static void draw_beacon(Canvas* canvas, App* app) {
    RadioState* r = &app->s.radio;
    char buf[40];
    if(r->slot < 0) return;
    const Beacon* b = &beacons[r->slot];
    uint8_t second;
    int32_t utc = hh_now_utc(app, &second);
    int32_t cycle = beacon_cycle_ms(r, utc, second);

    canvas_set_font(canvas, FontPrimary);
    snprintf(buf, sizeof(buf), "%s", b->call);
    canvas_draw_str(canvas, 2, 36, buf);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(canvas, 126, 36, AlignRight, AlignBottom, b->on_air ? b->where : "OFF AIR");

    // Puissance du trait en cours
    static const char* const watts[4] = {"100W", "10W", "1W", "0.1W"};
    uint8_t level = r->timeline[(cycle % 10000) / HH_TICK_MS];
    for(uint8_t d = 0; d < 4; d++) {
        int32_t x = 4 + d * 31;
        bool lit = (level == 100 && d == 0 && (cycle % 10000) > 5000) || (level == 45 && d == 1) ||
                   (level == 20 && d == 2) || (level == 8 && d == 3);
        if(lit) {
            canvas_draw_box(canvas, x, 40, 28, 9);
            hh_bg(canvas, app);
        } else {
            canvas_draw_frame(canvas, x, 40, 28, 9);
        }
        canvas_set_font(canvas, FontBatteryPercent);
        canvas_draw_str_aligned(canvas, x + 14, 47, AlignCenter, AlignBottom, watts[d]);
        hh_fg(canvas, app);
    }
    snprintf(
        buf,
        sizeof(buf),
        "Slot %d/18  next %s in %lds",
        r->slot + 1,
        beacons[(r->slot + 1) % 18].call,
        (long)(10 - (cycle % 10000) / 1000));
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 2, 61, buf);
}

static void draw_decoder(Canvas* canvas, App* app, const Station* st) {
    RadioState* r = &app->s.radio;

    hh_fg(canvas, app);
    canvas_draw_box(canvas, 0, 0, HH_W, 10);
    hh_bg(canvas, app);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 2, 8, st->name);
    canvas_set_font(canvas, FontBatteryPercent);
    canvas_draw_str_aligned(canvas, 126, 8, AlignRight, AlignBottom, is_realtime(st) ? "LIVE SIM" : "SIM");
    hh_fg(canvas, app);

    if(st->sound == SndDcf77) {
        draw_dcf77(canvas, app);
        return;
    }

    // Enveloppe du signal
    for(int32_t x = 0; x < HH_W; x++) {
        if(r->env[x]) canvas_draw_line(canvas, x, 22, x, 22 - (r->env[x] > 11 ? 11 : r->env[x]));
    }
    canvas_draw_line(canvas, 0, 23, HH_W - 1, 23);

    if(st->sound == SndWwv || st->sound == SndChu) {
        draw_wwv(canvas, app);
        return;
    }
    if(st->sound == SndBeacon) {
        draw_beacon(canvas, app);
        return;
    }

    // Texte decode : les 4 dernieres lignes du terminal
    const Term* term = &app->term;
    int32_t last = term->col ? term->row : term->row - 1;
    canvas_set_font(canvas, FontKeyboard);
    for(int32_t i = 0; i < 4; i++) {
        int32_t row = last - 3 + i;
        if(row >= 0 && row < TERM_ROWS) canvas_draw_str(canvas, 1, 33 + i * 10, term->line[row]);
    }
}

// Decoupe le texte en lignes de 124 px ; dessine les lignes [skip, skip + 6[ et renvoie le total
static int32_t info_layout(Canvas* canvas, const char* text, int32_t skip, bool draw) {
    char line[64];
    int32_t count = 0;
    const char* p = text;
    canvas_set_font(canvas, FontSecondary);

    while(*p) {
        // Ligne de tableau : colonnes aux taquets, sans retour a la ligne
        const char* eol = strchr(p, '\n');
        if(!eol) eol = p + strlen(p);
        const char* tab = memchr(p, '\t', (size_t)(eol - p));
        if(tab) {
            static const uint8_t stops[4] = {0, 32, 60, 98};
            uint8_t col = 0;
            while(p < eol && col < 4) {
                const char* end = memchr(p, '\t', (size_t)(eol - p));
                if(!end) end = eol;
                size_t cell = (size_t)(end - p) < sizeof(line) - 1 ? (size_t)(end - p) : sizeof(line) - 1;
                memcpy(line, p, cell);
                line[cell] = '\0';
                if(draw && count >= skip && count < skip + 6) {
                    canvas_draw_str(canvas, stops[col], 18 + (count - skip) * 9, line);
                }
                col++;
                p = end < eol ? end + 1 : eol;
            }
            count++;
            p = *eol ? eol + 1 : eol;
            continue;
        }
        size_t len = 0;
        size_t fit = 0;
        while(p[len] && p[len] != '\n' && len < sizeof(line) - 1) {
            memcpy(line, p, len + 1);
            line[len + 1] = '\0';
            if(canvas_string_width(canvas, line) > 124) break;
            len++;
            if(p[len] == ' ' || p[len] == '\0' || p[len] == '\n') fit = len;
        }
        if(p[len] == '\0' || p[len] == '\n') fit = len;
        if(fit == 0) fit = len ? len : 1;
        memcpy(line, p, fit);
        line[fit] = '\0';
        if(draw && count >= skip && count < skip + 6) {
            canvas_draw_str(canvas, 1, 18 + (count - skip) * 9, line);
        }
        count++;
        p += fit;
        if(*p == '\n') {
            p++;
        } else {
            while(*p == ' ') p++;
        }
    }
    return count;
}

// Page de texte defilante, avec un bandeau titre
static void draw_page(Canvas* canvas, App* app, const Station* st, const char* label, const char* text) {
    RadioState* r = &app->s.radio;

    hh_fg(canvas, app);
    canvas_draw_box(canvas, 0, 0, HH_W, 10);
    hh_bg(canvas, app);
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 2, 9, st->name);
    int32_t name_w = canvas_string_width(canvas, st->name);
    canvas_set_font(canvas, FontBatteryPercent);
    if(name_w + 6 + canvas_string_width(canvas, label) < 124) {
        canvas_draw_str_aligned(canvas, 126, 8, AlignRight, AlignBottom, label);
    }
    hh_fg(canvas, app);

    int32_t total = info_layout(canvas, text, 0, false);
    r->scroll_max = total > 6 ? (uint8_t)(total - 6) : 0;
    if(r->scroll > r->scroll_max) r->scroll = r->scroll_max;
    info_layout(canvas, text, r->scroll, true);
    if(total > 6) {
        int32_t track = HH_H - 11;
        int32_t size = track * 6 / total;
        int32_t offset = (track - size) * r->scroll / (total - 6);
        canvas_draw_box(canvas, HH_W - 2, 11 + offset, 2, size);
    }
}

void radio_draw(Canvas* canvas, App* app) {
    RadioState* r = &app->s.radio;
    const Station* st = &stations[r->list[r->pos]];
    hh_fg(canvas, app);
    if(r->view == 0) {
        draw_receiver(canvas, app, st);
    } else if(r->view == 1) {
        draw_decoder(canvas, app, st);
    } else if(r->view == 2) {
        static char text[768];
        char label[16];
        uint8_t second;
        int32_t now = hh_now_utc(app, &second);
        snprintf(label, sizeof(label), "UTC %02ld:%02ld", (long)(now % 1440 / 60), (long)(now % 60));
        build_schedule(app, st, text, sizeof(text));
        draw_page(canvas, app, st, label, text);
    } else {
        draw_page(canvas, app, st, st->nick, st->info);
    }
}

/* ---------- Touches ---------- */

void radio_input(App* app, InputKey key, InputType type) {
    RadioState* r = &app->s.radio;
    if(type != InputTypeShort && type != InputTypeRepeat) return;

    switch(key) {
    case InputKeyRight:
    case InputKeyLeft:
        if(r->count < 2) break;
        r->pos = key == InputKeyRight ? (r->pos + 1) % r->count : (r->pos + r->count - 1) % r->count;
        station_start(app, true);
        break;
    case InputKeyOk:
        if(type == InputTypeShort) r->muted = !r->muted;
        break;
    case InputKeyDown:
        // Les pages de texte defilent d'abord, puis on passe a la vue suivante
        if(r->view >= 2 && r->scroll < r->scroll_max) {
            r->scroll++;
        } else if(r->view < 3) {
            r->view++;
            r->scroll = 0;
            r->scroll_max = 0;
        }
        break;
    case InputKeyUp:
        if(r->view >= 2 && r->scroll > 0) {
            r->scroll--;
        } else if(r->view > 0) {
            r->view--;
            r->scroll = 0;
            r->scroll_max = 0;
        }
        break;
    default:
        break;
    }
}
