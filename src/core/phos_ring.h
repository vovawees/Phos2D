#pragma once

#include "scene/phos_contracts.h"
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>

#define PHOS_RING_SLOTS 4u

typedef struct PhosFramePacket {
    alignas(16) uint64_t seq;
    uint64_t static_gen;
    uint64_t scene_gen;
    uint64_t cursor_gen;
    float    inv_world[2];
    float    cam_subtex[2];
    float    cam_origin[2];
    float    time_sec;
    float    s0;
    uint32_t light_count;
    uint32_t hero_count;
    uint32_t static_occ_count;
    uint32_t dyn_occ_count;
    uint32_t mode;
    uint32_t dbg_flags;
    PhosGpuLight    *lights;
    PhosGpuLight    *heroes;
    PhosGpuOccluder *static_occs;
    PhosGpuOccluder *dyn_occs;
} PhosFramePacket;

typedef struct PhosUploadRing {
    alignas(64) PhosFramePacket  slots[PHOS_RING_SLOTS];
    alignas(64) _Atomic uint64_t write_seq;
    alignas(64) _Atomic uint64_t read_seq;
} PhosUploadRing;

static inline void phos_ring_init(PhosUploadRing *r, PhosArena *perm) {
    *r = (PhosUploadRing){0};
    for (uint32_t i = 0; i < PHOS_RING_SLOTS; ++i) {
        r->slots[i].lights      = phos_push_array(perm, PhosGpuLight, PHOS_MAX_LIGHTS);
        r->slots[i].heroes      = phos_push_array(perm, PhosGpuLight, PHOS_MAX_HERO);
        r->slots[i].static_occs = phos_push_array(perm, PhosGpuOccluder, PHOS_MAX_OCCLUDERS);
        r->slots[i].dyn_occs    = phos_push_array(perm, PhosGpuOccluder, PHOS_MAX_OCCLUDERS);
    }
    atomic_init(&r->write_seq, 0);
    atomic_init(&r->read_seq, 0);
}

static inline PhosFramePacket *phos_ring_begin_write(PhosUploadRing *r, uint64_t *out_next_seq) {
    uint64_t w  = atomic_load_explicit(&r->write_seq, memory_order_relaxed);
    uint64_t rd = atomic_load_explicit(&r->read_seq,  memory_order_acquire);
    if (w - rd >= (PHOS_RING_SLOTS - 1u)) return NULL;
    uint64_t next = w + 1u;
    *out_next_seq = next;
    PhosFramePacket *pkt = &r->slots[next % PHOS_RING_SLOTS];
    pkt->seq = next;
    return pkt;
}

static inline void phos_ring_publish(PhosUploadRing *r, uint64_t seq) {
    atomic_store_explicit(&r->write_seq, seq, memory_order_release);
}
static inline const PhosFramePacket *phos_ring_acquire_latest(PhosUploadRing *r) {
    uint64_t w  = atomic_load_explicit(&r->write_seq, memory_order_acquire);
    uint64_t rd = atomic_load_explicit(&r->read_seq,  memory_order_relaxed);
    return (w == rd) ? NULL : &r->slots[w % PHOS_RING_SLOTS];
}
static inline void phos_ring_commit_read(PhosUploadRing *r, uint64_t seq) {
    atomic_store_explicit(&r->read_seq, seq, memory_order_release);
}
