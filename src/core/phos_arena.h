#pragma once

#include "phos_platform.h"
#include "phos_types.h"
#include <string.h>

typedef struct PhosArena {
    alignas(64) uint8_t *base;
    size_t   reserved;
    size_t   committed;
    size_t   offset;
    size_t   commit_chunk;
} PhosArena;

typedef struct PhosArenaTemp {
    PhosArena *arena;
    size_t     saved_offset;
} PhosArenaTemp;

static inline bool phos_arena_init(PhosArena *a, size_t reserve_bytes, size_t commit_chunk) {
    size_t ps = phos_os_page_size();
    if (commit_chunk < ps) commit_chunk = PHOS_KIB(64);
    commit_chunk = PHOS_ALIGN_UP(commit_chunk, ps);
    reserve_bytes = PHOS_ALIGN_UP(reserve_bytes, commit_chunk);

    void *mem = phos_vm_reserve(reserve_bytes);
    if (!mem) return false;

    *a = (PhosArena){
        .base = (uint8_t *)mem,
        .reserved = reserve_bytes,
        .committed = 0,
        .offset = 0,
        .commit_chunk = commit_chunk,
    };
    return true;
}

static inline void phos_arena_destroy(PhosArena *a) {
    if (a->base) {
        phos_vm_release(a->base, a->reserved);
    }
    *a = (PhosArena){0};
}

static inline void *phos_arena_push(PhosArena *a, size_t size, size_t align, bool zero_init) {
    if (align == 0) align = 16;
    size_t start = PHOS_ALIGN_UP(a->offset, align);
    size_t end = start + size;
    if (PHOS_UNLIKELY(end < start || end > a->reserved)) {
        return NULL;
    }
    if (PHOS_UNLIKELY(end > a->committed)) {
        size_t target = PHOS_ALIGN_UP(end, a->commit_chunk);
        if (target > a->reserved) target = a->reserved;
        if (!phos_vm_commit(a->base + a->committed, target - a->committed)) {
            return NULL;
        }
        a->committed = target;
    }
    void *ptr = a->base + start;
    a->offset = end;
    if (zero_init) {
        memset(ptr, 0, size);
    }
    return ptr;
}

#define phos_push_struct(a, T)        ((T *)phos_arena_push((a), sizeof(T), alignof(T), true))
#define phos_push_array(a, T, count)  ((T *)phos_arena_push((a), sizeof(T) * (size_t)(count), alignof(T), true))

static inline void phos_arena_reset(PhosArena *a) {
    a->offset = 0;
}

static inline PhosArenaTemp phos_arena_temp_begin(PhosArena *a) {
    return (PhosArenaTemp){ .arena = a, .saved_offset = a->offset };
}

static inline void phos_arena_temp_end(PhosArenaTemp t) {
    t.arena->offset = t.saved_offset;
}
