/*
 * Flipverse - emulator/runtime/string.c
 *
 * FuriString: a growable C string, same functions as the firmware (which wraps M*LIB).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "runtime.h"

struct FuriString {
    char* data;
    size_t size;
    size_t capacity;
};

static void fs_grow(FuriString* s, size_t size) {
    if(size + 1 <= s->capacity) return;
    size_t capacity = s->capacity ? s->capacity : 16;
    while(capacity < size + 1) capacity *= 2;
    char* data = realloc(s->data, capacity);
    furi_check(data);
    s->data = data;
    s->capacity = capacity;
}

static void fs_setn(FuriString* s, const char* str, size_t n) {
    fs_grow(s, n);
    memmove(s->data, str, n);
    s->size = n;
    s->data[n] = '\0';
}

FuriString* furi_string_alloc(void) {
    FuriString* s = calloc(1, sizeof(FuriString));
    fs_grow(s, 0);
    s->data[0] = '\0';
    return s;
}

FuriString* furi_string_alloc_set(const FuriString* source) {
    FuriString* s = furi_string_alloc();
    fs_setn(s, source->data, source->size);
    return s;
}

FuriString* furi_string_alloc_set_str(const char cstr_source[]) {
    FuriString* s = furi_string_alloc();
    fs_setn(s, cstr_source, strlen(cstr_source));
    return s;
}

FuriString* furi_string_alloc_vprintf(const char format[], va_list args) {
    FuriString* s = furi_string_alloc();
    furi_string_vprintf(s, format, args);
    return s;
}

FuriString* furi_string_alloc_printf(const char format[], ...) {
    va_list args;
    va_start(args, format);
    FuriString* s = furi_string_alloc_vprintf(format, args);
    va_end(args);
    return s;
}

FuriString* furi_string_alloc_move(FuriString* source) {
    return source;
}

void furi_string_free(FuriString* s) {
    if(!s) return;
    free(s->data);
    free(s);
}

void furi_string_reserve(FuriString* s, size_t size) {
    fs_grow(s, size);
}

void furi_string_reset(FuriString* s) {
    s->size = 0;
    s->data[0] = '\0';
}

void furi_string_swap(FuriString* a, FuriString* b) {
    FuriString tmp = *a;
    *a = *b;
    *b = tmp;
}

void furi_string_move(FuriString* a, FuriString* b) {
    free(a->data);
    *a = *b;
    free(b);
}

size_t furi_string_hash(const FuriString* s) {
    size_t h = 5381;
    for(size_t i = 0; i < s->size; i++) h = h * 33 + (uint8_t)s->data[i];
    return h;
}

size_t furi_string_size(const FuriString* s) {
    return s->size;
}

bool furi_string_empty(const FuriString* s) {
    return s->size == 0;
}

char furi_string_get_char(const FuriString* s, size_t index) {
    furi_check(index < s->size);
    return s->data[index];
}

const char* furi_string_get_cstr(const FuriString* s) {
    return s->data;
}

void furi_string_set(FuriString* s, FuriString* source) {
    if(s != source) fs_setn(s, source->data, source->size);
}

void furi_string_set_str(FuriString* s, const char cstr[]) {
    fs_setn(s, cstr, strlen(cstr));
}

void furi_string_set_strn(FuriString* s, const char cstr[], size_t n) {
    size_t len = strnlen(cstr, n);
    fs_setn(s, cstr, len);
}

void furi_string_set_char(FuriString* s, size_t index, const char c) {
    furi_check(index < s->size);
    s->data[index] = c;
}

int furi_string_cmp(const FuriString* a, const FuriString* b) {
    return strcmp(a->data, b->data);
}

int furi_string_cmp_str(const FuriString* a, const char cstring[]) {
    return strcmp(a->data, cstring);
}

int furi_string_cmpi(const FuriString* a, const FuriString* b) {
    return strcasecmp(a->data, b->data);
}

int furi_string_cmpi_str(const FuriString* a, const char cstring[]) {
    return strcasecmp(a->data, cstring);
}

size_t furi_string_search_str(const FuriString* s, const char needle[], size_t start) {
    if(start > s->size) return FURI_STRING_FAILURE;
    const char* found = strstr(s->data + start, needle);
    return found ? (size_t)(found - s->data) : FURI_STRING_FAILURE;
}

size_t furi_string_search(const FuriString* s, const FuriString* needle, size_t start) {
    return furi_string_search_str(s, needle->data, start);
}

size_t furi_string_search_char(const FuriString* s, char c, size_t start) {
    for(size_t i = start; i < s->size; i++)
        if(s->data[i] == c) return i;
    return FURI_STRING_FAILURE;
}

size_t furi_string_search_rchar(const FuriString* s, char c, size_t start) {
    for(size_t i = s->size; i > start; i--)
        if(s->data[i - 1] == c) return i - 1;
    return FURI_STRING_FAILURE;
}

bool furi_string_equal(const FuriString* a, const FuriString* b) {
    return a->size == b->size && memcmp(a->data, b->data, a->size) == 0;
}

bool furi_string_equal_str(const FuriString* a, const char cstring[]) {
    return strcmp(a->data, cstring) == 0;
}

void furi_string_push_back(FuriString* s, char c) {
    fs_grow(s, s->size + 1);
    s->data[s->size++] = c;
    s->data[s->size] = '\0';
}

void furi_string_cat_str(FuriString* s, const char cstring[]) {
    size_t n = strlen(cstring);
    fs_grow(s, s->size + n);
    memmove(s->data + s->size, cstring, n + 1);
    s->size += n;
}

void furi_string_cat(FuriString* a, const FuriString* b) {
    if(a == b) {
        FuriString* copy = furi_string_alloc_set(b);
        furi_string_cat_str(a, copy->data);
        furi_string_free(copy);
    } else {
        furi_string_cat_str(a, b->data);
    }
}

int furi_string_cat_vprintf(FuriString* s, const char format[], va_list args) {
    va_list copy;
    va_copy(copy, args);
    int n = vsnprintf(NULL, 0, format, copy);
    va_end(copy);
    if(n < 0) return n;
    fs_grow(s, s->size + (size_t)n);
    vsnprintf(s->data + s->size, (size_t)n + 1, format, args);
    s->size += (size_t)n;
    return n;
}

int furi_string_cat_printf(FuriString* s, const char format[], ...) {
    va_list args;
    va_start(args, format);
    int n = furi_string_cat_vprintf(s, format, args);
    va_end(args);
    return n;
}

int furi_string_vprintf(FuriString* s, const char format[], va_list args) {
    // Le format peut pointer dans la chaine elle-meme : on ecrit dans une copie
    FuriString* out = furi_string_alloc();
    int n = furi_string_cat_vprintf(out, format, args);
    fs_setn(s, out->data, out->size);
    furi_string_free(out);
    return n;
}

int furi_string_printf(FuriString* s, const char format[], ...) {
    va_list args;
    va_start(args, format);
    int n = furi_string_vprintf(s, format, args);
    va_end(args);
    return n;
}

bool furi_string_start_with_str(const FuriString* s, const char start[]) {
    return strncmp(s->data, start, strlen(start)) == 0;
}

bool furi_string_start_with(const FuriString* s, const FuriString* start) {
    return furi_string_start_with_str(s, start->data);
}

bool furi_string_end_with_str(const FuriString* s, const char end[]) {
    size_t n = strlen(end);
    return n <= s->size && memcmp(s->data + s->size - n, end, n) == 0;
}

bool furi_string_end_with(const FuriString* s, const FuriString* end) {
    return furi_string_end_with_str(s, end->data);
}

void furi_string_left(FuriString* s, size_t index) {
    if(index < s->size) {
        s->size = index;
        s->data[index] = '\0';
    }
}

void furi_string_right(FuriString* s, size_t index) {
    if(index >= s->size) {
        furi_string_reset(s);
        return;
    }
    fs_setn(s, s->data + index, s->size - index);
}

void furi_string_mid(FuriString* s, size_t index, size_t size) {
    furi_string_right(s, index);
    furi_string_left(s, size);
}

void furi_string_trim(FuriString* s, const char chars[]) {
    size_t start = 0, end = s->size;
    while(start < end && strchr(chars, s->data[start])) start++;
    while(end > start && strchr(chars, s->data[end - 1])) end--;
    fs_setn(s, s->data + start, end - start);
}

void furi_string_replace_at(FuriString* s, size_t pos, size_t len, const char replace[]) {
    furi_check(pos <= s->size);
    if(pos + len > s->size) len = s->size - pos;
    size_t n = strlen(replace);
    FuriString* out = furi_string_alloc();
    fs_setn(out, s->data, pos);
    furi_string_cat_str(out, replace);
    furi_string_cat_str(out, s->data + pos + len);
    fs_setn(s, out->data, out->size);
    furi_string_free(out);
    (void)n;
}

size_t furi_string_replace_str(FuriString* s, const char needle[], const char replace[], size_t start) {
    size_t pos = furi_string_search_str(s, needle, start);
    if(pos != FURI_STRING_FAILURE) furi_string_replace_at(s, pos, strlen(needle), replace);
    return pos;
}

void furi_string_replace_all_str(FuriString* s, const char needle[], const char replace[]) {
    size_t n = strlen(needle), r = strlen(replace);
    if(!n) return;
    size_t pos = 0;
    while((pos = furi_string_search_str(s, needle, pos)) != FURI_STRING_FAILURE) {
        furi_string_replace_at(s, pos, n, replace);
        pos += r;
    }
}

void furi_string_replace_all(FuriString* s, const FuriString* needle, const FuriString* replace) {
    furi_string_replace_all_str(s, needle->data, replace->data);
}

size_t furi_string_utf8_length(FuriString* s) {
    size_t n = 0;
    for(size_t i = 0; i < s->size; i++)
        if(((uint8_t)s->data[i] & 0xC0) != 0x80) n++;
    return n;
}
