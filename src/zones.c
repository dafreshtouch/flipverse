/*
 * Flippywood - src/zones.c
 * Utilise par : toutes les apps (moteur commun)
 *
 * Fuseaux horaires et calendrier.
 *
 * L'horloge du Flipper donne l'heure locale, sans notion de fuseau. On lui dit
 * donc dans quelle ville on se trouve ("Home zone" dans le menu) ; l'heure des
 * autres villes s'en deduit, changements d'heure ete / hiver compris.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include "app.h"

typedef enum {
    DstNone,
    DstEurope, // dernier dimanche de mars -> dernier dimanche d'octobre, a 01:00 UTC
    DstUsa, // 2e dimanche de mars -> 1er dimanche de novembre, a 02:00 heure locale
    DstAustralia, // 1er dimanche d'octobre -> 1er dimanche d'avril (hemisphere sud)
} DstRule;

// Classees d'ouest en est. offset_min = decalage UTC en heure d'hiver.
// Coordonnees en centiemes de degre, pour les heures du soleil.
static const Zone zones[ZONE_COUNT] = {
    {"LAX", "Los Angeles", -480, DstUsa, 3405, -11824},
    {"NYC", "New York", -300, DstUsa, 4071, -7401},
    {"SAO", "Sao Paulo", -180, DstNone, -2355, -4663},
    {"UTC", "UTC", 0, DstNone, 5148, 0}, // Greenwich
    {"LON", "London", 0, DstEurope, 5151, -13},
    {"BRU", "Brussels", 60, DstEurope, 5085, 435},
    {"DXB", "Dubai", 240, DstNone, 2520, 5527},
    {"DEL", "Delhi", 330, DstNone, 2861, 7721},
    {"BKK", "Bangkok", 420, DstNone, 1376, 10050},
    {"HKG", "Hong Kong", 480, DstNone, 2232, 11417},
    {"TYO", "Tokyo", 540, DstNone, 3568, 13969},
    {"SYD", "Sydney", 600, DstAustralia, -3387, 15121},
};

const Zone* zone_get(uint8_t index) {
    return &zones[index % ZONE_COUNT];
}

/* ---------- Calendrier ---------- */

static int32_t floor_div(int32_t a, int32_t b) {
    return a / b - ((a % b != 0) && ((a < 0) != (b < 0)));
}

// Nombre de jours depuis le 1er janvier 1970
int32_t cal_days(int32_t year, int32_t month, int32_t day) {
    if(month <= 2) year--;
    int32_t era = floor_div(year, 400);
    int32_t yoe = year - era * 400;
    int32_t doy = (153 * (month > 2 ? month - 3 : month + 9) + 2) / 5 + day - 1;
    int32_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

void cal_date(int32_t days, int32_t* year, int32_t* month, int32_t* day) {
    days += 719468;
    int32_t era = floor_div(days, 146097);
    int32_t doe = days - era * 146097;
    int32_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    int32_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    int32_t mp = (5 * doy + 2) / 153;
    *day = doy - (153 * mp + 2) / 5 + 1;
    *month = mp < 10 ? mp + 3 : mp - 9;
    *year = yoe + era * 400 + (*month <= 2);
}

// 0 = lundi ... 6 = dimanche (le 1er janvier 1970 etait un jeudi)
int32_t cal_weekday(int32_t days) {
    int32_t wd = (days + 3) % 7;
    return wd < 0 ? wd + 7 : wd;
}

// Numero de semaine ISO 8601 : la semaine 1 est celle qui contient le premier jeudi
int32_t cal_iso_week(int32_t days) {
    int32_t thursday = days - cal_weekday(days) + 3;
    int32_t year, month, day;
    cal_date(thursday, &year, &month, &day);
    return (thursday - cal_days(year, 1, 1)) / 7 + 1;
}

int32_t cal_month_days(int32_t year, int32_t month) {
    int32_t next_year = month == 12 ? year + 1 : year;
    int32_t next_month = month == 12 ? 1 : month + 1;
    return cal_days(next_year, next_month, 1) - cal_days(year, month, 1);
}

// n-ieme dimanche du mois, en jours depuis 1970
static int32_t nth_sunday(int32_t year, int32_t month, int32_t n) {
    int32_t first = cal_days(year, month, 1);
    return first + (6 - cal_weekday(first)) + 7 * (n - 1);
}

// Dernier dimanche d'un mois de 31 jours (mars, octobre)
static int32_t last_sunday(int32_t year, int32_t month) {
    int32_t last = cal_days(year, month, 31);
    return last - (cal_weekday(last) + 1) % 7;
}

/* ---------- Decalage UTC d'une ville a un instant donne ---------- */

// utc_min : minutes UTC depuis 1970. Retourne le decalage en minutes, heure d'ete comprise.
static int32_t zone_offset(const Zone* zone, int32_t utc_min, int32_t year) {
    int32_t std = zone->offset_min;
    int32_t start, end;
    bool summer = false;

    switch(zone->dst) {
    case DstEurope:
        start = last_sunday(year, 3) * 1440 + 60;
        end = last_sunday(year, 10) * 1440 + 60;
        summer = utc_min >= start && utc_min < end;
        break;
    case DstUsa:
        start = nth_sunday(year, 3, 2) * 1440 + 120 - std;
        end = nth_sunday(year, 11, 1) * 1440 + 60 - std;
        summer = utc_min >= start && utc_min < end;
        break;
    case DstAustralia:
        start = nth_sunday(year, 10, 1) * 1440 + 120 - std;
        end = nth_sunday(year, 4, 1) * 1440 + 120 - std;
        summer = utc_min >= start || utc_min < end;
        break;
    default:
        break;
    }
    return std + (summer ? 60 : 0);
}

int32_t zone_offset_at(uint8_t zone, int32_t utc_min) {
    int32_t year, month, day;
    cal_date(floor_div(utc_min, 1440), &year, &month, &day);
    return zone_offset(zone_get(zone), utc_min, year);
}

/* ---------- Conversion ---------- */

void zone_convert(
    uint8_t home,
    uint8_t target,
    uint16_t year,
    uint8_t month,
    uint8_t day,
    uint8_t hour,
    uint8_t minute,
    ZoneTime* out) {
    const Zone* home_zone = zone_get(home);
    const Zone* target_zone = zone_get(target);

    // Heure locale -> UTC
    int32_t home_days = cal_days(year, month, day);
    int32_t local_min = home_days * 1440 + hour * 60 + minute;
    int32_t utc_min = local_min - zone_offset(home_zone, local_min - home_zone->offset_min, year);

    // UTC -> heure de la ville demandee
    int32_t offset = zone_offset(target_zone, utc_min, year);
    int32_t target_min = utc_min + offset;
    int32_t target_days = target_min / 1440;

    out->hour = (uint8_t)((target_min % 1440) / 60);
    out->minute = (uint8_t)(target_min % 60);
    out->day_delta = (int8_t)(target_days - home_days);
    out->offset_min = (int16_t)offset;
}

int32_t hh_now_utc(const App* app, uint8_t* second) {
    uint8_t hour, minute, month, day;
    uint16_t year;
    hh_clock(&hour, &minute, second, &year, &month, &day);
    const Zone* home = zone_get(app->zone_home);
    int32_t local_min = cal_days(year, month, day) * 1440 + hour * 60 + minute;
    return local_min - zone_offset(home, local_min - home->offset_min, year);
}
