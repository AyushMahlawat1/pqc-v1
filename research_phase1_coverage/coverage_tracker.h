/**
 * coverage_tracker.h — Dynamic NTT Butterfly Coverage Instrumentation
 *
 * Provides per-butterfly bitmask tracking for ML-KEM-768 decapsulation.
 * Distinguishes: executed vs monitored, forward vs inverse, unique vs repeated.
 *
 * Operation ID encoding:
 *   op_id = (direction << 15) | (layer << 7) | butterfly_idx
 *   direction: 0 = Forward (CT), 1 = Inverse (GS)
 *   layer:     1..7  (3 bits in positions 7-9; note layer=0 unused)
 *   butterfly: 0..127 (7 bits in positions 0-6)
 *
 * Total unique operation IDs: 2 directions × 7 layers × 128 butterflies = 1,792
 * Total executions per decapsulation:
 *   Forward: 6 poly calls × 896 = 5,376
 *   Inverse: 5 poly calls × 896 = 4,480
 *   Grand total: 9,856
 *
 * Project: ASTRA-Sec / TFIB ML-KEM-768 Fault Resilience Research
 * Research Phase 1 — Task 1: Dynamic Coverage Instrumentation
 * Date: 2026-11-10
 */

#ifndef COVERAGE_TRACKER_H
#define COVERAGE_TRACKER_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

/* =========================================================================
 * Constants
 * ========================================================================= */

#define COVTRK_N_DIRECTIONS  2    /* forward=0, inverse=1 */
#define COVTRK_N_LAYERS      7    /* layer 1..7 */
#define COVTRK_N_BUTTERFLIES 128  /* butterfly 0..127 per layer */

/* Total unique (direction, layer, butterfly) triples */
#define COVTRK_UNIQUE_OPS    (COVTRK_N_DIRECTIONS * COVTRK_N_LAYERS * COVTRK_N_BUTTERFLIES)
/* = 2 × 7 × 128 = 1,792 */

/* Expected total butterfly executions in one full ML-KEM-768 decapsulation:
 *   Forward:  6 polyvec/poly calls × 896 = 5,376
 *   Inverse:  5 polyvec/poly calls × 896 = 4,480
 *   Total:    9,856
 */
#define COVTRK_EXPECTED_FORWARD_TOTAL 5376u
#define COVTRK_EXPECTED_INVERSE_TOTAL 4480u
#define COVTRK_EXPECTED_TOTAL         9856u

/* Bitmask storage: 1,792 bits = 224 bytes */
#define COVTRK_BITMAP_BYTES  ((COVTRK_UNIQUE_OPS + 7) / 8)

/* Direction constants */
#define COVTRK_DIR_FORWARD   0
#define COVTRK_DIR_INVERSE   1

/* =========================================================================
 * Operation ID helpers
 * ========================================================================= */

/**
 * Encode a butterfly identifier into a flat operation ID.
 *
 * @param dir     0=forward (CT), 1=inverse (GS)
 * @param layer   1..7
 * @param b_idx   0..127
 * @return        flat operation ID in [0, COVTRK_UNIQUE_OPS)
 *                or COVTRK_UNIQUE_OPS on invalid input
 */
static inline unsigned covtrk_op_id(unsigned dir, unsigned layer, unsigned b_idx) {
    if (dir > 1 || layer < 1 || layer > 7 || b_idx > 127) {
        return COVTRK_UNIQUE_OPS; /* sentinel: invalid */
    }
    /* layer-1 maps 1..7 → 0..6 */
    return (dir * COVTRK_N_LAYERS * COVTRK_N_BUTTERFLIES)
         + ((layer - 1) * COVTRK_N_BUTTERFLIES)
         + b_idx;
}

/**
 * Decode an operation ID back to (dir, layer, b_idx).
 * Returns false if op_id is out of range.
 */
static inline bool covtrk_decode_op_id(unsigned op_id,
                                        unsigned *dir,
                                        unsigned *layer,
                                        unsigned *b_idx) {
    if (op_id >= COVTRK_UNIQUE_OPS) return false;
    *dir   = op_id / (COVTRK_N_LAYERS * COVTRK_N_BUTTERFLIES);
    unsigned rem = op_id % (COVTRK_N_LAYERS * COVTRK_N_BUTTERFLIES);
    *layer = rem / COVTRK_N_BUTTERFLIES + 1;
    *b_idx = rem % COVTRK_N_BUTTERFLIES;
    return true;
}

/* =========================================================================
 * Bitmap helpers (inline, no dynamic allocation)
 * ========================================================================= */

static inline void covtrk_bitmap_set(uint8_t *bm, unsigned op_id) {
    if (op_id < COVTRK_UNIQUE_OPS) {
        bm[op_id / 8] |= (uint8_t)(1u << (op_id % 8));
    }
}

static inline bool covtrk_bitmap_get(const uint8_t *bm, unsigned op_id) {
    if (op_id >= COVTRK_UNIQUE_OPS) return false;
    return (bm[op_id / 8] >> (op_id % 8)) & 1u;
}

static inline unsigned covtrk_bitmap_popcount(const uint8_t *bm) {
    unsigned count = 0;
    for (unsigned i = 0; i < COVTRK_BITMAP_BYTES; i++) {
        uint8_t b = bm[i];
        while (b) { count += (b & 1u); b >>= 1; }
    }
    return count;
}

/* =========================================================================
 * Per-operation execution counters
 * Stack-allocated fixed-size arrays. No malloc.
 * ========================================================================= */

typedef struct {
    uint16_t exec_count;      /* how many times this op was executed */
    uint16_t monitor_count;   /* how many times monitoring was invoked */
} covtrk_op_counters_t;

/* =========================================================================
 * Coverage tracker state (single global instance, reset between experiments)
 * ========================================================================= */

typedef struct {
    /* Master enable switch (for overhead benchmarking / correctness) */
    bool enabled;

    /* Bitmaps: set when at least one execution/monitoring event occurred */
    uint8_t executed_bitmap[COVTRK_BITMAP_BYTES];
    uint8_t monitored_bitmap[COVTRK_BITMAP_BYTES];

    /* Per-operation counters */
    covtrk_op_counters_t counters[COVTRK_UNIQUE_OPS];

    /* Aggregate scalar counters */
    uint32_t total_exec_events;         /* sum of all execution events */
    uint32_t total_monitor_events;      /* sum of all monitoring events */
    uint32_t total_forward_exec;        /* forward butterfly execution events */
    uint32_t total_inverse_exec;        /* inverse butterfly execution events */
    uint32_t total_forward_monitor;     /* forward butterfly monitor events */
    uint32_t total_inverse_monitor;     /* inverse butterfly monitor events */

    /* Derived / computed at report time */
    unsigned unique_executed;           /* popcount(executed_bitmap) */
    unsigned unique_monitored;          /* popcount(monitored_bitmap) */

    /* Fault injection state (populated externally) */
    bool fault_injected;
    unsigned fault_dir;
    unsigned fault_layer;
    unsigned fault_b_idx;
    char fault_type[32];
    bool fault_detected;
    bool recovery_attempted;
    bool recovered;

    /* Output correctness */
    bool output_correct;

    /* Experiment metadata */
    char experiment_id[32];
    char configuration[32];     /* BASELINE, TFIB_REF, TFIB_META */
    char implementation[16];    /* e.g. "mlk-C-gcc1320" */
} covtrk_state_t;

/* Global singleton — single-threaded use only */
extern covtrk_state_t g_covtrk;

/* =========================================================================
 * Public API
 * ========================================================================= */

/**
 * Initialize the tracker before an experiment.
 * Clears all bitmaps, counters, and metadata. Sets enabled = true.
 */
void covtrk_init(const char *experiment_id,
                 const char *configuration,
                 const char *implementation);

/**
 * Reset between experiments (alias for re-init with same metadata).
 */
void covtrk_reset(void);

/**
 * Enable or disable tracking dynamically (e.g. for overhead measurement).
 */
void covtrk_set_enabled(bool enabled);
bool covtrk_is_enabled(void);

/**
 * Record a butterfly EXECUTION event.
 * Call this every time a butterfly is computed, regardless of monitoring.
 *
 * @param dir     0=forward, 1=inverse
 * @param layer   1..7
 * @param b_idx   0..127
 */
void covtrk_record_execution(unsigned dir, unsigned layer, unsigned b_idx);

/**
 * Record a butterfly MONITORING event.
 * Call this only when the actual invariant-checking or TFIB monitor is invoked.
 * A butterfly may be executed without being monitored (e.g., BASELINE mode skips TFIB).
 *
 * @param dir     0=forward, 1=inverse
 * @param layer   1..7
 * @param b_idx   0..127
 */
void covtrk_record_monitoring(unsigned dir, unsigned layer, unsigned b_idx);

/**
 * Set fault injection metadata (called after arming fault, before running).
 */
void covtrk_set_fault(unsigned dir, unsigned layer, unsigned b_idx,
                      const char *fault_type);

/**
 * Set fault outcome metadata.
 */
void covtrk_set_fault_outcome(bool detected, bool recovery_attempted, bool recovered);

/**
 * Set output correctness.
 */
void covtrk_set_output_correct(bool correct);

/**
 * Finalize derived metrics (call before reporting).
 */
void covtrk_finalize(void);

/**
 * Print a human-readable summary to stdout.
 */
void covtrk_print_summary(void);

/**
 * Write per-butterfly rows to the given CSV FILE*.
 * Writes header if write_header=true.
 */
void covtrk_write_csv_rows(FILE *fp, bool write_header);

/**
 * Write a one-line experiment summary row to fp.
 * Writes header if write_header=true.
 */
void covtrk_write_summary_row(FILE *fp, bool write_header);

/* =========================================================================
 * Independent validation API (separate expected-set generator)
 * ========================================================================= */

/**
 * Build the expected operation set independently from the instrumentation.
 * Uses only the NTT loop bounds: layers 1..7, butterflies 0..127, two directions.
 * Populates out_bitmap with the expected operation IDs.
 * Returns the expected operation count (should be COVTRK_UNIQUE_OPS = 1,792).
 */
unsigned covtrk_build_expected_set(uint8_t out_bitmap[COVTRK_BITMAP_BYTES]);

/**
 * Compare expected set against executed set.
 * Writes results to the provided output pointers.
 *
 * @param expected_bm    bitmap from covtrk_build_expected_set()
 * @param executed_bm    bitmap from g_covtrk.executed_bitmap
 * @param out_missing    count of ops in expected but not in executed
 * @param out_extra      count of ops in executed but not in expected
 */
void covtrk_validate_coverage(const uint8_t expected_bm[COVTRK_BITMAP_BYTES],
                               const uint8_t executed_bm[COVTRK_BITMAP_BYTES],
                               unsigned *out_missing,
                               unsigned *out_extra);

#ifdef __cplusplus
}
#endif

#endif /* COVERAGE_TRACKER_H */
