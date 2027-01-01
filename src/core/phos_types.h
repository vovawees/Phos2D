#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define PHOS_MIB(x) ((size_t)(x) * 1024u * 1024u)
#define PHOS_KIB(x) ((size_t)(x) * 1024u)

#define PHOS_ALIGN_UP(x, a) (((size_t)(x) + ((size_t)(a) - 1u)) & ~((size_t)(a) - 1u))

/* Packed 20-bit slot index (~1M entities) + 12-bit generation counter */
typedef uint32_t PhosHandle;
#define PHOS_HANDLE_INVALID UINT32_MAX
#define PHOS_HANDLE_IDX_MASK 0x000FFFFFu
#define PHOS_HANDLE_GEN_SHIFT 20u

static inline PhosHandle phos_handle_make(uint32_t idx, uint32_t gen) {
    return (idx & PHOS_HANDLE_IDX_MASK) | ((gen & 0xFFFu) << PHOS_HANDLE_GEN_SHIFT);
}
static inline uint32_t phos_handle_idx(PhosHandle h) { return h & PHOS_HANDLE_IDX_MASK; }
static inline uint32_t phos_handle_gen(PhosHandle h) { return h >> PHOS_HANDLE_GEN_SHIFT; }

/* Default M0 internal low-res target (matches Potato preset!) */
#define PHOS_M0_WIDTH  320u
#define PHOS_M0_HEIGHT 180u
