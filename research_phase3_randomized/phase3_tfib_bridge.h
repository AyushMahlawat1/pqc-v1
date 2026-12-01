#ifndef PHASE3_TFIB_BRIDGE_H
#define PHASE3_TFIB_BRIDGE_H

#include "tfib_common.h"
#include "tfib_core.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    PHASE3_DIR_FORWARD = 0,
    PHASE3_DIR_INVERSE = 1,
    PHASE3_DIR_ANY     = 2
} phase3_dir_t;

void phase3_fault_reset(void);
void phase3_fault_arm(
    tfib_fault_locus_t locus,
    phase3_dir_t dir,
    unsigned layer,
    unsigned b_idx,
    uint8_t bit,
    bool persistent,
    bool is_sham
);

uint64_t phase3_get_sham_invocations(void);

#ifdef __cplusplus
}
#endif

#endif /* PHASE3_TFIB_BRIDGE_H */
