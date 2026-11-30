/*
 * Flipverse - emulator/runtime/timer.c
 *
 * Software timers. As on the Flipper, every timer callback runs in one service thread
 * (FreeRTOS' timer task), so a callback may block for a while without stopping the others.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include <stdlib.h>

#include "runtime.h"

struct FuriTimer {
    FuriTimerCallback callback;
    void* context;
    FuriTimerType type;
    uint32_t period;
    uint32_t expire;
    bool running;
    bool deleted;
    bool in_callback;
    FuriTimer* next;
};

typedef struct Pending {
    FuriTimerPendigCallback callback;
    void* context;
    uint32_t arg;
    struct Pending* next;
} Pending;

static FuriTimer* timers;
static Pending* pending;
static int service_token;

FuriTimer* furi_timer_alloc(FuriTimerCallback func, FuriTimerType type, void* context) {
    furi_check(func);
    FuriTimer* t = calloc(1, sizeof(FuriTimer));
    t->callback = func;
    t->context = context;
    t->type = type;
    t->next = timers;
    timers = t;
    return t;
}

void furi_timer_free(FuriTimer* t) {
    if(!t) return;
    t->running = false;
    if(t->in_callback) {
        t->deleted = true; // libere par le service apres le callback
        return;
    }
    for(FuriTimer** p = &timers; *p; p = &(*p)->next) {
        if(*p == t) {
            *p = t->next;
            break;
        }
    }
    free(t);
}

FuriStatus furi_timer_start(FuriTimer* t, uint32_t ticks) {
    furi_check(t && ticks > 0 && ticks < (1u << 31));
    t->period = ticks;
    t->expire = furi_get_tick() + ticks;
    t->running = true;
    emu_wake(&service_token);
    return FuriStatusOk;
}

FuriStatus furi_timer_restart(FuriTimer* t, uint32_t ticks) {
    return furi_timer_start(t, ticks);
}

FuriStatus furi_timer_stop(FuriTimer* t) {
    furi_check(t);
    t->running = false;
    emu_wake(&service_token);
    return FuriStatusOk;
}

uint32_t furi_timer_is_running(FuriTimer* t) {
    return t->running;
}

uint32_t furi_timer_get_expire_time(FuriTimer* t) {
    return t->expire;
}

void furi_timer_pending_callback(FuriTimerPendigCallback callback, void* context, uint32_t arg) {
    Pending* p = calloc(1, sizeof(Pending));
    p->callback = callback;
    p->context = context;
    p->arg = arg;
    Pending** tail = &pending;
    while(*tail) tail = &(*tail)->next;
    *tail = p;
    emu_wake(&service_token);
}

static int32_t timer_service(void* context) {
    UNUSED(context);
    for(;;) {
        while(pending) {
            Pending* p = pending;
            pending = p->next;
            p->callback(p->context, p->arg);
            free(p);
        }
        uint32_t now = furi_get_tick();
        uint32_t wait = FuriWaitForever;
        for(FuriTimer* t = timers; t; t = t->next) {
            if(!t->running) continue;
            int32_t left = (int32_t)(t->expire - now);
            if(left <= 0) {
                if(t->type == FuriTimerTypePeriodic) {
                    t->expire += t->period;
                    // Apres une longue pause (onglet cache), on ne rattrape pas toutes les periodes
                    if((int32_t)(t->expire - now) <= 0) t->expire = now + t->period;
                } else {
                    t->running = false;
                }
                t->in_callback = true;
                t->callback(t->context);
                t->in_callback = false;
                if(t->deleted) {
                    furi_timer_free(t); // demande pendant le callback
                }
                wait = 0; // la liste a pu changer : on recommence
                break;
            }
            if((uint32_t)left < wait) wait = (uint32_t)left;
        }
        if(wait) emu_block(&service_token, wait);
    }
    return 0;
}

void emu_timer_service_start(void) {
    emu_thread_spawn("TimerSvc", 1024, timer_service, NULL);
}
