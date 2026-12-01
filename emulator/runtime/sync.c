/*
 * Flipverse - emulator/runtime/sync.c
 *
 * Message queues, mutexes, semaphores, event flags, publish/subscribe and records.
 * Same behaviour as the furi core of the firmware, on top of emu_block() and emu_wake().
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include <stdlib.h>
#include <string.h>

#include "runtime.h"

/* ---------- Message queue ---------- */

struct FuriMessageQueue {
    uint8_t* data;
    uint32_t capacity;
    uint32_t size;
    uint32_t head;
    uint32_t count;
};

FuriMessageQueue* furi_message_queue_alloc(uint32_t msg_count, uint32_t msg_size) {
    furi_check(msg_count > 0 && msg_size > 0);
    FuriMessageQueue* q = calloc(1, sizeof(FuriMessageQueue));
    q->data = malloc((size_t)msg_count * msg_size);
    q->capacity = msg_count;
    q->size = msg_size;
    return q;
}

void furi_message_queue_free(FuriMessageQueue* q) {
    if(!q) return;
    free(q->data);
    free(q);
}

FuriStatus furi_message_queue_put(FuriMessageQueue* q, const void* msg, uint32_t timeout) {
    furi_check(q && msg);
    if(timeout == 0) emu_preempt_point();
    EMU_WAIT_UNTIL(q->count < q->capacity, q, timeout, return timeout ? FuriStatusErrorTimeout : FuriStatusErrorResource);
    uint32_t slot = (q->head + q->count) % q->capacity;
    memcpy(q->data + (size_t)slot * q->size, msg, q->size);
    q->count++;
    emu_wake(q);
    return FuriStatusOk;
}

FuriStatus furi_message_queue_get(FuriMessageQueue* q, void* msg, uint32_t timeout) {
    furi_check(q && msg);
    if(timeout == 0) emu_preempt_point();
    EMU_WAIT_UNTIL(q->count > 0, q, timeout, return timeout ? FuriStatusErrorTimeout : FuriStatusErrorResource);
    memcpy(msg, q->data + (size_t)q->head * q->size, q->size);
    q->head = (q->head + 1) % q->capacity;
    q->count--;
    emu_wake(q);
    return FuriStatusOk;
}

uint32_t furi_message_queue_get_capacity(FuriMessageQueue* q) {
    return q->capacity;
}

uint32_t furi_message_queue_get_message_size(FuriMessageQueue* q) {
    return q->size;
}

uint32_t furi_message_queue_get_count(FuriMessageQueue* q) {
    emu_preempt_point();
    return q->count;
}

uint32_t furi_message_queue_get_space(FuriMessageQueue* q) {
    return q->capacity - q->count;
}

FuriStatus furi_message_queue_reset(FuriMessageQueue* q) {
    q->head = 0;
    q->count = 0;
    emu_wake(q);
    return FuriStatusOk;
}

/* ---------- Mutex ---------- */

struct FuriMutex {
    FuriMutexType type;
    FuriThreadId owner;
    uint32_t depth;
};

FuriMutex* furi_mutex_alloc(FuriMutexType type) {
    FuriMutex* m = calloc(1, sizeof(FuriMutex));
    m->type = type;
    return m;
}

void furi_mutex_free(FuriMutex* m) {
    free(m);
}

FuriStatus furi_mutex_acquire(FuriMutex* m, uint32_t timeout) {
    if(emu_in_isr()) furi_crash("furi_mutex_acquire in an interrupt callback (crashes on a Flipper)");
    furi_check(m);
    FuriThreadId me = furi_thread_get_current_id();
    if(m->depth > 0 && m->owner == me) {
        if(m->type == FuriMutexTypeRecursive) {
            m->depth++;
            return FuriStatusOk;
        }
        if(me) furi_crash("furi_mutex_acquire: the thread already holds this mutex (deadlock)");
    }
    EMU_WAIT_UNTIL(m->depth == 0, m, timeout, return timeout ? FuriStatusErrorTimeout : FuriStatusErrorResource);
    m->owner = me;
    m->depth = 1;
    return FuriStatusOk;
}

FuriStatus furi_mutex_release(FuriMutex* m) {
    furi_check(m);
    if(m->depth == 0 || m->owner != furi_thread_get_current_id()) return FuriStatusErrorResource;
    if(--m->depth == 0) {
        m->owner = NULL;
        emu_wake(m);
    }
    return FuriStatusOk;
}

void* furi_mutex_get_owner(FuriMutex* m) {
    return m->depth ? m->owner : NULL;
}

/* ---------- Semaphore ---------- */

struct FuriSemaphore {
    uint32_t max;
    uint32_t count;
};

FuriSemaphore* furi_semaphore_alloc(uint32_t max_count, uint32_t initial_count) {
    furi_check(max_count > 0 && initial_count <= max_count);
    FuriSemaphore* s = calloc(1, sizeof(FuriSemaphore));
    s->max = max_count;
    s->count = initial_count;
    return s;
}

void furi_semaphore_free(FuriSemaphore* s) {
    free(s);
}

FuriStatus furi_semaphore_acquire(FuriSemaphore* s, uint32_t timeout) {
    if(timeout == 0) emu_preempt_point();
    EMU_WAIT_UNTIL(s->count > 0, s, timeout, return timeout ? FuriStatusErrorTimeout : FuriStatusErrorResource);
    s->count--;
    return FuriStatusOk;
}

FuriStatus furi_semaphore_release(FuriSemaphore* s) {
    if(s->count >= s->max) return FuriStatusErrorResource;
    s->count++;
    emu_wake(s);
    return FuriStatusOk;
}

uint32_t furi_semaphore_get_count(FuriSemaphore* s) {
    return s->count;
}

/* ---------- Event flags ---------- */

struct FuriEventFlag {
    uint32_t flags;
};

FuriEventFlag* furi_event_flag_alloc(void) {
    return calloc(1, sizeof(FuriEventFlag));
}

void furi_event_flag_free(FuriEventFlag* e) {
    free(e);
}

uint32_t furi_event_flag_set(FuriEventFlag* e, uint32_t flags) {
    e->flags |= flags;
    emu_wake(e);
    return e->flags;
}

uint32_t furi_event_flag_clear(FuriEventFlag* e, uint32_t flags) {
    uint32_t before = e->flags;
    e->flags &= ~flags;
    return before;
}

uint32_t furi_event_flag_get(FuriEventFlag* e) {
    emu_preempt_point();
    return e->flags;
}

uint32_t furi_event_flag_wait(FuriEventFlag* e, uint32_t flags, uint32_t options, uint32_t timeout) {
    bool all = options & FuriFlagWaitAll;
#define FLAGS_READY (all ? (e->flags & flags) == flags : (e->flags & flags) != 0)
    EMU_WAIT_UNTIL(FLAGS_READY, e, timeout, return (uint32_t)FuriFlagErrorTimeout);
#undef FLAGS_READY
    uint32_t result = e->flags;
    if(!(options & FuriFlagNoClear)) e->flags &= ~flags;
    return result;
}

/* ---------- Publish / subscribe ---------- */

struct FuriPubSubSubscription {
    FuriPubSubCallback callback;
    void* context;
    FuriPubSubSubscription* next;
};

struct FuriPubSub {
    FuriPubSubSubscription* subscriptions;
};

FuriPubSub* furi_pubsub_alloc(void) {
    return calloc(1, sizeof(FuriPubSub));
}

void furi_pubsub_free(FuriPubSub* p) {
    if(!p) return;
    while(p->subscriptions) {
        FuriPubSubSubscription* s = p->subscriptions;
        p->subscriptions = s->next;
        free(s);
    }
    free(p);
}

FuriPubSubSubscription* furi_pubsub_subscribe(FuriPubSub* p, FuriPubSubCallback callback, void* context) {
    FuriPubSubSubscription* s = calloc(1, sizeof(FuriPubSubSubscription));
    s->callback = callback;
    s->context = context;
    FuriPubSubSubscription** tail = &p->subscriptions;
    while(*tail) tail = &(*tail)->next;
    *tail = s;
    return s;
}

void furi_pubsub_unsubscribe(FuriPubSub* p, FuriPubSubSubscription* subscription) {
    for(FuriPubSubSubscription** s = &p->subscriptions; *s; s = &(*s)->next) {
        if(*s == subscription) {
            *s = subscription->next;
            free(subscription);
            return;
        }
    }
}

void furi_pubsub_publish(FuriPubSub* p, void* message) {
    for(FuriPubSubSubscription* s = p->subscriptions; s;) {
        FuriPubSubSubscription* next = s->next; // le callback peut se desabonner
        s->callback(message, s->context);
        s = next;
    }
}

/* ---------- Stream buffer ---------- */

struct FuriStreamBuffer {
    uint8_t* data;
    size_t capacity;
    size_t head;
    size_t count;
    size_t trigger;
};

FuriStreamBuffer* furi_stream_buffer_alloc(size_t size, size_t trigger_level) {
    furi_check(size > 0);
    FuriStreamBuffer* b = calloc(1, sizeof(FuriStreamBuffer));
    b->data = malloc(size);
    b->capacity = size;
    b->trigger = trigger_level ? trigger_level : 1;
    return b;
}

void furi_stream_buffer_free(FuriStreamBuffer* b) {
    if(!b) return;
    free(b->data);
    free(b);
}

bool furi_stream_set_trigger_level(FuriStreamBuffer* b, size_t trigger_level) {
    if(trigger_level > b->capacity) return false;
    b->trigger = trigger_level ? trigger_level : 1;
    return true;
}

size_t furi_stream_buffer_send(FuriStreamBuffer* b, const void* data, size_t length, uint32_t timeout) {
    furi_check(b && (data || !length));
    // Depuis une interruption, le firmware n'attend jamais
    if(emu_in_isr()) timeout = 0;
    if(timeout == 0) emu_preempt_point();
    size_t sent = 0;
    const uint8_t* p = data;
    while(sent < length) {
        if(b->count == b->capacity) {
            EMU_WAIT_UNTIL(b->count < b->capacity, b, timeout, goto done);
        }
        while(sent < length && b->count < b->capacity) {
            b->data[(b->head + b->count) % b->capacity] = p[sent++];
            b->count++;
        }
        emu_wake(b);
    }
done:
    return sent;
}

size_t furi_stream_buffer_receive(FuriStreamBuffer* b, void* data, size_t length, uint32_t timeout) {
    furi_check(b && (data || !length));
    if(timeout == 0) emu_preempt_point();
    size_t want = length < b->trigger ? length : b->trigger;
    EMU_WAIT_UNTIL(b->count >= want, b, timeout, break);
    size_t n = b->count < length ? b->count : length;
    uint8_t* p = data;
    for(size_t i = 0; i < n; i++) {
        p[i] = b->data[b->head];
        b->head = (b->head + 1) % b->capacity;
    }
    b->count -= n;
    if(n) emu_wake(b);
    return n;
}

size_t furi_stream_buffer_bytes_available(FuriStreamBuffer* b) {
    emu_preempt_point();
    return b->count;
}

size_t furi_stream_buffer_spaces_available(FuriStreamBuffer* b) {
    return b->capacity - b->count;
}

bool furi_stream_buffer_is_full(FuriStreamBuffer* b) {
    return b->count == b->capacity;
}

bool furi_stream_buffer_is_empty(FuriStreamBuffer* b) {
    return b->count == 0;
}

FuriStatus furi_stream_buffer_reset(FuriStreamBuffer* b) {
    b->head = 0;
    b->count = 0;
    emu_wake(b);
    return FuriStatusOk;
}

/* ---------- Records ---------- */

typedef struct Record {
    char* name;
    void* data;
    uint32_t holders;
    struct Record* next;
} Record;

static Record* records;

static Record* record_find(const char* name) {
    for(Record* r = records; r; r = r->next)
        if(strcmp(r->name, name) == 0) return r;
    return NULL;
}

void furi_record_create(const char* name, void* data) {
    Record* r = record_find(name);
    if(!r) {
        r = calloc(1, sizeof(Record));
        r->name = strdup(name);
        r->next = records;
        records = r;
    }
    r->data = data;
    emu_wake(r);
}

bool furi_record_destroy(const char* name) {
    Record* r = record_find(name);
    if(!r || r->holders) return false;
    r->data = NULL;
    return true;
}

bool furi_record_exists(const char* name) {
    Record* r = record_find(name);
    return r && r->data;
}

void* furi_record_open(const char* name) {
    furi_check(name);
    Record* r = record_find(name);
    if(!r || !r->data) {
        // Comme le firmware, attend qu'un thread cree le record ; un service du firmware que
        // l'emulateur n'a pas (loader, cli, bt...) n'arrive jamais : un objet neutre apres 1 s
        if(!r) {
            furi_record_create(name, NULL);
            r = record_find(name);
        }
        EMU_WAIT_UNTIL(r->data != NULL, r, 1000, break);
        if(!r->data) {
            emu_logf(FuriLogLevelWarn, "record \"%s\" is not emulated: the app gets an empty service", name);
            r->data = calloc(1, 512);
        }
    }
    r->holders++;
    return r->data;
}

void furi_record_close(const char* name) {
    Record* r = record_find(name);
    if(r && r->holders) r->holders--;
}
