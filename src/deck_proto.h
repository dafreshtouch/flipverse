/*
 * Flippywood - src/deck_proto.h
 * Utilise par : les cinq apps (deck.c) et le firmware du boitier (deck/firmware)
 *
 * Protocole serie entre l'app Flipper et le boitier Flippywood Deck (ESP32 + grand ecran).
 * L'app (deck.c) et le firmware du boitier (deck/firmware/src/main.cpp) incluent tous deux
 * ce fichier : une seule definition pour les deux cotes.
 *
 * Liaison : USART du Flipper, broches GPIO 13 (TX) et 14 (RX), 8N1, DECK_BAUD.
 *
 * Paquet : 0xA5 0x5A | type | longueur (2 octets, petit-boutiste) | donnees | CRC-8
 * Le CRC-8 (polynome 0x07, depart 0) couvre type, longueur et donnees.
 *
 * Le boitier envoie DECK_PKT_DECK_HELLO toutes les 500 ms. Des que le Flipper l'entend,
 * il repond par DECK_PKT_HELLO puis envoie l'ecran : une image complete (DECK_PKT_FULL)
 * puis seulement les differences (DECK_PKT_DELTA). Sans nouvelles de l'autre pendant
 * DECK_TIMEOUT_MS, chacun considere la liaison coupee. Aucun octet ne part du Flipper
 * tant qu'aucun boitier ne s'est annonce.
 *
 * Ecran : 128 x 64 pixels, 1024 octets au format du tampon u8g2 du Flipper :
 * 8 bandes de 8 lignes ; octet = bande * 128 + x ; bit n = ligne bande * 8 + n.
 * Bit a 1 = pixel noir sur l'ecran du Flipper.
 *
 * DELTA : numero d'image (1 octet) puis une suite de blocs :
 *   0x80 | (n - 1)  : n octets inchanges (n = 1..128)
 *   (n - 1), n octets : n octets a remplacer (n = 1..128)
 * Un numero d'image qui ne suit pas le precedent fait demander une image complete.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#pragma once

#define DECK_PROTO_VERSION 1
#define DECK_BAUD          921600
#define DECK_SYNC0         0xA5
#define DECK_SYNC1         0x5A
#define DECK_FB_W          128
#define DECK_FB_H          64
#define DECK_FB_SIZE       (DECK_FB_W * DECK_FB_H / 8)
#define DECK_MAX_PAYLOAD   (DECK_FB_SIZE + 64)
#define DECK_TIMEOUT_MS    2000
#define DECK_NAME_MAX      20

// Flipper -> boitier
#define DECK_PKT_HELLO 0x01 // version, nom de l'app (texte, sans zero final)
#define DECK_PKT_FULL  0x02 // numero d'image, 1024 octets
#define DECK_PKT_DELTA 0x03 // numero d'image, blocs (voir plus haut)
#define DECK_PKT_BYE   0x04 // l'app se ferme

// Boitier -> Flipper
#define DECK_PKT_DECK_HELLO 0x81 // version ; envoye toutes les 500 ms
#define DECK_PKT_INPUT      0x82 // touche, type (valeurs ci-dessous)
#define DECK_PKT_REQ_FULL   0x83 // demande une image complete

// Touches et types d'appui : memes valeurs que InputKey / InputType du Flipper
#define DECK_KEY_UP    0
#define DECK_KEY_DOWN  1
#define DECK_KEY_RIGHT 2
#define DECK_KEY_LEFT  3
#define DECK_KEY_OK    4
#define DECK_KEY_BACK  5
#define DECK_KEY_COUNT 6

#define DECK_TYPE_PRESS   0
#define DECK_TYPE_RELEASE 1
#define DECK_TYPE_SHORT   2
#define DECK_TYPE_LONG    3
#define DECK_TYPE_REPEAT  4

static inline unsigned char deck_crc8(unsigned char crc, const unsigned char* data, unsigned int len) {
    while(len--) {
        crc ^= *data++;
        for(int i = 0; i < 8; i++) crc = (crc & 0x80) ? (unsigned char)((crc << 1) ^ 0x07) : (unsigned char)(crc << 1);
    }
    return crc;
}
