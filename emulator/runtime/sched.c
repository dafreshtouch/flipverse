/*
 * Flipverse - emulator/runtime/sched.c
 *
 * Kernel and threads. FreeRTOS on the Flipper preempts threads; here they are cooperative:
 * a thread runs until it waits (queue, mutex, delay, flags...) and the host then runs the
 * next one. Every wait goes through emu_block(), so app code written for the Flipper runs
 * unchanged. A thread that polls in a loop without waiting is paused now and then by
 * emu_preempt_point(), so it cannot freeze the page.
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include <stdlib.h>
#include <string.h>

#include "runtime.h"

#define THREAD_MIN_STACK  (32 * 1024)
#define THREAD_STACK_MULT 8 // les trames WebAssembly sont plus grosses que celles de l'ARM
#define PREEMPT_CALLS     4000

typedef enum {
    SchedNew,
    SchedReady,
    SchedWaiting,
    SchedFinished,
} SchedState;

struct FuriThread {
    char* name;
    char* appid;
    FuriThreadCallback callback;
    void* context;
    size_t stack_size;
    FuriThreadPriority priority;
    FuriThreadState state;
    FuriThreadStateCallback state_callback;
    void* state_context;
    int32_t return_code;
    uint32_t flags;

    SchedState sched;
    const void* wait_object;
    uint32_t wake_tick;
    bool wait_forever;
    bool woken;
    uint32_t slice; // derniere tranche ou le thread a tourne
    uint8_t* stack;
    size_t stack_alloc;
    void* host;
    FuriThread* next;
};

static FuriThread* threads;
static FuriThread* current;
static FuriThread* last_run;
static uint32_t slice_id = 1;
static uint32_t preempt_calls;
static uint32_t clock_tick;
static int32_t isr_depth; // > 0 : un callback d'interruption tourne (hw.c)

void emu_isr_enter(void) {
    isr_depth++;
}

void emu_isr_leave(void) {
    isr_depth--;
}

bool emu_in_isr(void) {
    return isr_depth > 0;
}

/* ---------- Kernel ---------- */


void emu_clock_tick_set(uint32_t tick) {
    clock_tick = tick;
}

uint32_t furi_get_tick(void) {
    emu_preempt_point();
    return clock_tick;
}

uint32_t furi_ms_to_ticks(uint32_t milliseconds) {
    return milliseconds; // noyau a 1000 Hz comme le Flipper
}

uint32_t furi_kernel_get_tick_frequency(void) {
    return 1000;
}

void furi_delay_tick(uint32_t ticks) {
    uint32_t until = clock_tick + ticks;
    if(ticks == 0) {
        furi_thread_yield();
        return;
    }
    while((int32_t)(until - clock_tick) > 0) {
        if(emu_block(NULL, until - clock_tick) == EmuWaitImpossible) break;
    }
}

void furi_delay_ms(uint32_t milliseconds) {
    furi_delay_tick(furi_ms_to_ticks(milliseconds));
}

void furi_delay_us(uint32_t microseconds) {
    // Attente active courte sur le Flipper : on rend la main si elle depasse une milliseconde
    if(microseconds >= 1000) furi_delay_ms(microseconds / 1000);
    else emu_preempt_point();
}

FuriStatus furi_delay_until_tick(uint32_t tick) {
    if((int32_t)(tick - clock_tick) > 0) furi_delay_tick(tick - clock_tick);
    return FuriStatusOk;
}

bool furi_kernel_is_irq_or_masked(void) {
    return isr_depth > 0;
}

int32_t furi_kernel_lock(void) {
    return 0;
}

int32_t furi_kernel_unlock(void) {
    return 0;
}

/* ---------- Scheduler ---------- */

bool emu_in_thread(void) {
    return current != NULL;
}

EmuWaitResult emu_block(const void* object, uint32_t timeout) {
    FuriThread* t = current;
    if(!t) return EmuWaitImpossible;
    // Sur le Flipper, attendre dans une interruption declenche furi_check : on fait pareil
    if(isr_depth > 0) furi_crash("blocking call in an interrupt callback (crashes on a Flipper)");
    t->wait_object = object;
    t->woken = false;
    t->wait_forever = timeout == FuriWaitForever;
    t->wake_tick = clock_tick + (t->wait_forever ? 0 : timeout);
    t->sched = SchedWaiting;
    preempt_calls = 0;
    host_yield();
    // Repris par emu_sched_next()
    return t->woken ? EmuWaitWoken : EmuWaitTimeout;
}

void emu_wake(const void* object) {
    for(FuriThread* t = threads; t; t = t->next) {
        if(t->sched == SchedWaiting && object && t->wait_object == object) {
            t->woken = true;
            t->sched = SchedReady;
        }
    }
}

void emu_preempt_point(void) {
    if(!current || isr_depth > 0) return;
    if(++preempt_calls < PREEMPT_CALLS) return;
    // Boucle d'attente active : on laisse passer le temps et les autres threads
    emu_block(NULL, 1);
}

static bool thread_due(const FuriThread* t) {
    if(t->sched == SchedReady || t->sched == SchedNew) return true;
    if(t->sched == SchedWaiting && !t->wait_forever) return (int32_t)(clock_tick - t->wake_tick) >= 0;
    return false;
}

EMU_EXPORT(emu_sched_slice) void emu_sched_slice(void) {
    slice_id++;
    current = NULL;
}

EMU_EXPORT(emu_sched_next) FuriThread* emu_sched_next(void) {
    current = NULL;
    if(!threads) return NULL;
    // Tourniquet a partir du thread suivant le dernier lance
    FuriThread* start = (last_run && last_run->next) ? last_run->next : threads;
    FuriThread* t = start;
    do {
        if(t->slice != slice_id && thread_due(t)) {
            if(t->sched == SchedWaiting) t->woken = false; // delai ecoule
            if(t->sched != SchedNew) t->sched = SchedReady;
            t->slice = slice_id;
            last_run = t;
            current = t;
            return t;
        }
        t = t->next ? t->next : threads;
    } while(t != start);
    // Un thread reveille pendant la tranche peut tourner a nouveau
    t = start;
    do {
        if(t->sched == SchedReady && t->woken) {
            t->woken = true;
            t->slice = slice_id;
            last_run = t;
            current = t;
            return t;
        }
        t = t->next ? t->next : threads;
    } while(t != start);
    return NULL;
}

EMU_EXPORT(emu_sched_next_wake) uint32_t emu_sched_next_wake(void) {
    uint32_t best = UINT32_MAX;
    for(FuriThread* t = threads; t; t = t->next) {
        if(t->sched == SchedReady || t->sched == SchedNew) return clock_tick;
        if(t->sched == SchedWaiting && !t->wait_forever && t->wake_tick < best) best = t->wake_tick;
    }
    return best;
}

static void thread_set_state(FuriThread* t, FuriThreadState state) {
    t->state = state;
    if(t->state_callback) t->state_callback(state, t->state_context);
}

EMU_EXPORT(emu_thread_run) void emu_thread_run(FuriThread* t) {
    // Avec Asyncify, cette fonction est aussi le point de reprise : rien avant l'appel
    // du callback ne doit dependre d'un etat global modifie pendant l'attente.
    if(t->sched == SchedNew) {
        t->sched = SchedReady;
        thread_set_state(t, FuriThreadStateRunning);
    }
    t->return_code = t->callback ? t->callback(t->context) : 0;
    t->sched = SchedFinished;
    thread_set_state(t, FuriThreadStateStopped);
    emu_wake(t); // furi_thread_join
}

EMU_EXPORT(emu_thread_finished) bool emu_thread_finished(FuriThread* t) {
    return t->sched == SchedFinished;
}

void** emu_thread_host_slot(FuriThread* t) {
    return &t->host;
}

EMU_EXPORT(emu_thread_stack) uint8_t* emu_thread_stack(FuriThread* t) {
    return t->stack;
}

EMU_EXPORT(emu_thread_stack_size) size_t emu_thread_stack_size(FuriThread* t) {
    return t->stack_alloc;
}

const char* emu_thread_name(FuriThread* t) {
    return t && t->name ? t->name : "?";
}

/* ---------- Threads ---------- */

FuriThread* furi_thread_alloc(void) {
    FuriThread* t = calloc(1, sizeof(FuriThread));
    t->priority = FuriThreadPriorityNormal;
    t->stack_size = 2048;
    t->state = FuriThreadStateStopped;
    t->sched = SchedFinished; // pas encore demarre
    if(current && current->appid) t->appid = strdup(current->appid);
    return t;
}

FuriThread* furi_thread_alloc_ex(const char* name, uint32_t stack_size, FuriThreadCallback callback, void* context) {
    FuriThread* t = furi_thread_alloc();
    furi_thread_set_name(t, name);
    t->stack_size = stack_size;
    t->callback = callback;
    t->context = context;
    return t;
}

static void thread_unlink(FuriThread* t) {
    for(FuriThread** p = &threads; *p; p = &(*p)->next) {
        if(*p == t) {
            *p = t->next;
            break;
        }
    }
    if(last_run == t) last_run = NULL;
}

void furi_thread_free(FuriThread* t) {
    if(!t) return;
    furi_check(t != current);
    if(t->sched != SchedFinished) furi_crash("furi_thread_free: the thread is still running");
    thread_unlink(t);
    free(t->stack);
    free(t->name);
    free(t->appid);
    free(t);
}

void furi_thread_set_name(FuriThread* t, const char* name) {
    free(t->name);
    t->name = name ? strdup(name) : NULL;
}

void furi_thread_set_appid(FuriThread* t, const char* appid) {
    free(t->appid);
    t->appid = appid ? strdup(appid) : NULL;
}

void furi_thread_set_stack_size(FuriThread* t, size_t stack_size) {
    t->stack_size = stack_size;
}

void furi_thread_set_callback(FuriThread* t, FuriThreadCallback callback) {
    t->callback = callback;
}

void furi_thread_set_context(FuriThread* t, void* context) {
    t->context = context;
}

void furi_thread_set_priority(FuriThread* t, FuriThreadPriority priority) {
    t->priority = priority;
}

void furi_thread_set_state_callback(FuriThread* t, FuriThreadStateCallback callback) {
    t->state_callback = callback;
}

void furi_thread_set_state_context(FuriThread* t, void* context) {
    t->state_context = context;
}

FuriThreadState furi_thread_get_state(FuriThread* t) {
    return t->state;
}

void furi_thread_start(FuriThread* t) {
    furi_check(t->sched == SchedFinished);
    size_t size = t->stack_size * THREAD_STACK_MULT;
    if(size < THREAD_MIN_STACK) size = THREAD_MIN_STACK;
    if(t->stack_alloc != size) {
        free(t->stack);
        t->stack = malloc(size);
        t->stack_alloc = size;
    }
    if(!t->stack) furi_crash("furi_thread_start: out of memory");
    t->sched = SchedNew;
    t->woken = false;
    t->flags = 0;
    t->slice = 0;
    t->host = NULL;
    thread_set_state(t, FuriThreadStateStarting);
    // En fin de liste : l'ordre de creation est l'ordre du tourniquet
    t->next = NULL;
    FuriThread** p = &threads;
    while(*p) p = &(*p)->next;
    *p = t;
}

bool furi_thread_join(FuriThread* t) {
    furi_check(t != current);
    EMU_WAIT_UNTIL(t->sched == SchedFinished, t, FuriWaitForever, return false);
    thread_unlink(t);
    return true;
}

FuriThreadId furi_thread_get_id(FuriThread* t) {
    return t;
}

int32_t furi_thread_get_return_code(FuriThread* t) {
    return t->return_code;
}

FuriThreadId furi_thread_get_current_id(void) {
    return current;
}

FuriThread* furi_thread_get_current(void) {
    return current;
}

const char* furi_thread_get_name(FuriThreadId id) {
    FuriThread* t = id;
    return t ? t->name : NULL;
}

const char* furi_thread_get_appid(FuriThreadId id) {
    FuriThread* t = id;
    return t && t->appid ? t->appid : emu_appid;
}

void furi_thread_yield(void) {
    // Les autres threads prets passent avant ; on reprend a la tranche suivante
    if(current) emu_block(NULL, 0);
}

uint32_t furi_thread_flags_set(FuriThreadId id, uint32_t flags) {
    FuriThread* t = id;
    if(!t || (flags & FuriFlagError)) return (uint32_t)FuriFlagErrorParameter;
    t->flags |= flags;
    uint32_t result = t->flags;
    emu_wake(&t->flags);
    return result;
}

uint32_t furi_thread_flags_clear(uint32_t flags) {
    if(!current) return (uint32_t)FuriFlagErrorISR;
    uint32_t before = current->flags;
    current->flags &= ~flags;
    return before;
}

uint32_t furi_thread_flags_get(void) {
    emu_preempt_point();
    return current ? current->flags : 0;
}

uint32_t furi_thread_flags_wait(uint32_t flags, uint32_t options, uint32_t timeout) {
    FuriThread* t = current;
    if(!t) return (uint32_t)FuriFlagErrorISR;
    bool all = options & FuriFlagWaitAll;
#define FLAGS_READY (all ? (t->flags & flags) == flags : (t->flags & flags) != 0)
    EMU_WAIT_UNTIL(FLAGS_READY, &t->flags, timeout, return (uint32_t)FuriFlagErrorTimeout);
#undef FLAGS_READY
    uint32_t result = t->flags;
    if(!(options & FuriFlagNoClear)) t->flags &= ~flags;
    return result;
}

size_t furi_thread_get_stack_space(FuriThreadId id) {
    FuriThread* t = id;
    return t ? t->stack_alloc : 0;
}

FuriThread* emu_thread_spawn(const char* name, uint32_t stack_size, FuriThreadCallback callback, void* context) {
    FuriThread* t = furi_thread_alloc_ex(name, stack_size, callback, context);
    furi_thread_start(t);
    return t;
}
