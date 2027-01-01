#pragma once

#include "phos_arena.h"
#include "phos_types.h"

/* Dense swap-and-pop slot allocator mapping generational PhosHandle -> dense index. */
typedef struct PhosSlotMap {
    uint32_t *sparse_dense; /* handle_idx -> dense_idx */
    uint32_t *sparse_gen;   /* handle_idx -> generation (12-bit) */
    uint32_t *free_list;    /* recycled handle indices */
    uint32_t *dense_to_id;  /* dense_idx -> handle_idx */
    uint32_t  capacity;
    uint32_t  count;
    uint32_t  free_count;
    uint32_t  next_new;
} PhosSlotMap;

static inline bool phos_slotmap_init(PhosSlotMap *m, PhosArena *a, uint32_t cap) {
    m->sparse_dense = phos_push_array(a, uint32_t, cap);
    m->sparse_gen   = phos_push_array(a, uint32_t, cap);
    m->free_list    = phos_push_array(a, uint32_t, cap);
    m->dense_to_id  = phos_push_array(a, uint32_t, cap);
    m->capacity = cap;
    m->count = 0;
    m->free_count = 0;
    m->next_new = 0;
    return m->sparse_dense && m->sparse_gen && m->free_list && m->dense_to_id;
}

static inline void phos_slotmap_clear(PhosSlotMap *m) {
    m->count = 0;
    m->free_count = 0;
    m->next_new = 0;
    /* Keep generations bumped to invalidate stale handles */
    for (uint32_t i = 0; i < m->capacity; ++i) {
        m->sparse_gen[i] = (m->sparse_gen[i] + 1u) & 0xFFFu;
    }
}

static inline PhosHandle phos_slotmap_alloc(PhosSlotMap *m, uint32_t *out_dense) {
    if (m->count >= m->capacity) return PHOS_HANDLE_INVALID;
    uint32_t id = (m->free_count > 0) ? m->free_list[--m->free_count] : m->next_new++;
    uint32_t dense = m->count++;
    m->sparse_dense[id] = dense;
    m->dense_to_id[dense] = id;
    *out_dense = dense;
    return phos_handle_make(id, m->sparse_gen[id]);
}

static inline bool phos_slotmap_resolve(const PhosSlotMap *m, PhosHandle h, uint32_t *out_dense) {
    if (h == PHOS_HANDLE_INVALID) return false;
    uint32_t id = phos_handle_idx(h);
    if (id >= m->next_new || m->sparse_gen[id] != phos_handle_gen(h)) return false;
    uint32_t d = m->sparse_dense[id];
    if (d >= m->count || m->dense_to_id[d] != id) return false;
    *out_dense = d;
    return true;
}

/* Returns swapped-in dense source index (or UINT32_MAX if removed element was last). */
static inline uint32_t phos_slotmap_free(PhosSlotMap *m, PhosHandle h, uint32_t *out_removed_dense) {
    uint32_t d = 0;
    if (!phos_slotmap_resolve(m, h, &d)) return UINT32_MAX;
    uint32_t id = phos_handle_idx(h);
    uint32_t last = --m->count;
    *out_removed_dense = d;
    m->sparse_gen[id] = (m->sparse_gen[id] + 1u) & 0xFFFu;
    m->free_list[m->free_count++] = id;
    if (d != last) {
        uint32_t moved_id = m->dense_to_id[last];
        m->dense_to_id[d] = moved_id;
        m->sparse_dense[moved_id] = d;
        return last;
    }
    return UINT32_MAX;
}
