/**
 * coverage_tracker.c — Implementation of dynamic NTT butterfly coverage tracking
 *
 * This module provides non-invasive instrumentation that wraps the existing
 * mlkem_fault_hooks monitor calls. It records which (direction, layer, butterfly)
 * triplets were actually executed and which were monitored.
 *
 * IMPORTANT: This file does NOT modify poly.c, kem.c, indcpa.c, or any
 * cryptographic source. It only adds bookkeeping in the monitoring path.
 *
 * Project: ASTRA-Sec / TFIB ML-KEM-768 Fault Resilience Research
 * Research Phase 1 — Task 1: Dynamic Coverage Instrumentation
 * Date: 2026-11-10
 */

#include "coverage_tracker.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

/* =========================================================================
 * Global singleton
 * ========================================================================= */

covtrk_state_t g_covtrk;

/* =========================================================================
 * Initialization & reset
 * ========================================================================= */

void covtrk_init(const char *experiment_id,
                 const char *configuration,
                 const char *implementation) {
    memset(&g_covtrk, 0, sizeof(g_covtrk));
    g_covtrk.enabled = true;

    /* Copy metadata strings safely */
    if (experiment_id) {
        snprintf(g_covtrk.experiment_id, sizeof(g_covtrk.experiment_id), "%s", experiment_id);
    }
    if (configuration) {
        snprintf(g_covtrk.configuration, sizeof(g_covtrk.configuration), "%s", configuration);
    }
    if (implementation) {
        snprintf(g_covtrk.implementation, sizeof(g_covtrk.implementation), "%s", implementation);
    }

    /* Bitmaps already zeroed by memset */
    /* Counters already zeroed by memset */
    /* Fault fields already zeroed by memset */
    g_covtrk.output_correct = false;
}

void covtrk_reset(void) {
    /* Preserve metadata strings and enabled status, clear everything else */
    char exp_id[32], cfg[32], impl[16];
    bool en = g_covtrk.enabled;
    snprintf(exp_id, sizeof(exp_id), "%s", g_covtrk.experiment_id);
    snprintf(cfg,    sizeof(cfg),    "%s", g_covtrk.configuration);
    snprintf(impl,   sizeof(impl),   "%s", g_covtrk.implementation);
    covtrk_init(exp_id, cfg, impl);
    g_covtrk.enabled = en;
}

void covtrk_set_enabled(bool enabled) {
    g_covtrk.enabled = enabled;
}

bool covtrk_is_enabled(void) {
    return g_covtrk.enabled;
}

/* =========================================================================
 * Core recording functions
 * ========================================================================= */

void covtrk_record_execution(unsigned dir, unsigned layer, unsigned b_idx) {
    if (!g_covtrk.enabled) return;

    unsigned op_id = covtrk_op_id(dir, layer, b_idx);
    if (op_id >= COVTRK_UNIQUE_OPS) return; /* invalid: silently ignore */

    /* Mark executed bitmap */
    covtrk_bitmap_set(g_covtrk.executed_bitmap, op_id);

    /* Increment per-op execution counter (saturate at UINT16_MAX) */
    if (g_covtrk.counters[op_id].exec_count < 0xFFFFu) {
        g_covtrk.counters[op_id].exec_count++;
    }

    /* Aggregate counters */
    g_covtrk.total_exec_events++;
    if (dir == COVTRK_DIR_FORWARD) {
        g_covtrk.total_forward_exec++;
    } else {
        g_covtrk.total_inverse_exec++;
    }
}

void covtrk_record_monitoring(unsigned dir, unsigned layer, unsigned b_idx) {
    if (!g_covtrk.enabled) return;

    unsigned op_id = covtrk_op_id(dir, layer, b_idx);
    if (op_id >= COVTRK_UNIQUE_OPS) return;

    /* Mark monitored bitmap */
    covtrk_bitmap_set(g_covtrk.monitored_bitmap, op_id);

    /* Increment per-op monitor counter */
    if (g_covtrk.counters[op_id].monitor_count < 0xFFFFu) {
        g_covtrk.counters[op_id].monitor_count++;
    }

    /* Aggregate counters */
    g_covtrk.total_monitor_events++;
    if (dir == COVTRK_DIR_FORWARD) {
        g_covtrk.total_forward_monitor++;
    } else {
        g_covtrk.total_inverse_monitor++;
    }
}

/* =========================================================================
 * Metadata setters
 * ========================================================================= */

void covtrk_set_fault(unsigned dir, unsigned layer, unsigned b_idx,
                      const char *fault_type) {
    g_covtrk.fault_injected = true;
    g_covtrk.fault_dir      = dir;
    g_covtrk.fault_layer    = layer;
    g_covtrk.fault_b_idx    = b_idx;
    if (fault_type) {
        snprintf(g_covtrk.fault_type, sizeof(g_covtrk.fault_type), "%s", fault_type);
    }
}

void covtrk_set_fault_outcome(bool detected, bool recovery_attempted, bool recovered) {
    g_covtrk.fault_detected       = detected;
    g_covtrk.recovery_attempted   = recovery_attempted;
    g_covtrk.recovered            = recovered;
}

void covtrk_set_output_correct(bool correct) {
    g_covtrk.output_correct = correct;
}

/* =========================================================================
 * Finalization — compute derived metrics
 * ========================================================================= */

void covtrk_finalize(void) {
    g_covtrk.unique_executed  = covtrk_bitmap_popcount(g_covtrk.executed_bitmap);
    g_covtrk.unique_monitored = covtrk_bitmap_popcount(g_covtrk.monitored_bitmap);
}

/* =========================================================================
 * Reporting — human readable
 * ========================================================================= */

void covtrk_print_summary(void) {
    covtrk_finalize();

    unsigned expected = COVTRK_UNIQUE_OPS;

    printf("=== Coverage Summary: %s (%s) ===\n",
           g_covtrk.experiment_id, g_covtrk.configuration);
    printf("  Total exec events       : %u\n",   g_covtrk.total_exec_events);
    printf("  Forward exec events     : %u  (expected %u)\n",
           g_covtrk.total_forward_exec, COVTRK_EXPECTED_FORWARD_TOTAL);
    printf("  Inverse exec events     : %u  (expected %u)\n",
           g_covtrk.total_inverse_exec, COVTRK_EXPECTED_INVERSE_TOTAL);
    printf("  Grand total (expect 9856): %u\n", g_covtrk.total_exec_events);
    printf("  Unique ops expected     : %u  (1792 = 2dir x 7layer x 128bfly)\n", expected);
    printf("  Unique ops executed     : %u\n",   g_covtrk.unique_executed);
    printf("  Unique ops monitored    : %u\n",   g_covtrk.unique_monitored);
    printf("  Total monitor events    : %u\n",   g_covtrk.total_monitor_events);

    double exec_cov = (expected > 0)
        ? (100.0 * g_covtrk.unique_executed) / expected : 0.0;
    double mon_cov = (g_covtrk.unique_executed > 0)
        ? (100.0 * g_covtrk.unique_monitored) / g_covtrk.unique_executed : 0.0;
    double exp_mon_cov = (expected > 0)
        ? (100.0 * g_covtrk.unique_monitored) / expected : 0.0;

    printf("  Execution coverage      : %.2f%%  (%u / %u unique)\n",
           exec_cov, g_covtrk.unique_executed, expected);
    printf("  Monitoring coverage     : %.2f%%  (%u monitored / %u executed)\n",
           mon_cov, g_covtrk.unique_monitored, g_covtrk.unique_executed);
    printf("  Expected-op monitoring  : %.2f%%  (%u monitored / %u expected)\n",
           exp_mon_cov, g_covtrk.unique_monitored, expected);

    /* Duplicate execution analysis */
    unsigned dup_ops = 0;
    uint32_t dup_events = 0;
    for (unsigned i = 0; i < COVTRK_UNIQUE_OPS; i++) {
        if (g_covtrk.counters[i].exec_count > 1) {
            dup_ops++;
            dup_events += (uint32_t)(g_covtrk.counters[i].exec_count - 1);
        }
    }
    printf("  Ops executed > 1x       : %u (extra events: %u)\n", dup_ops, dup_events);

    /* Unmonitored executed ops */
    unsigned exec_not_mon = 0;
    for (unsigned i = 0; i < COVTRK_UNIQUE_OPS; i++) {
        if (covtrk_bitmap_get(g_covtrk.executed_bitmap, i) &&
            !covtrk_bitmap_get(g_covtrk.monitored_bitmap, i)) {
            exec_not_mon++;
        }
    }
    printf("  Executed but unmonitored: %u unique ops\n", exec_not_mon);

    /* Ops not executed at all */
    unsigned not_executed = expected - g_covtrk.unique_executed;
    printf("  Expected but not executed: %u\n", not_executed);

    printf("  Output correct          : %s\n",
           g_covtrk.output_correct ? "YES" : "NO");

    if (g_covtrk.fault_injected) {
        printf("  Fault injected          : dir=%u layer=%u b_idx=%u type=%s\n",
               g_covtrk.fault_dir, g_covtrk.fault_layer,
               g_covtrk.fault_b_idx, g_covtrk.fault_type);
        printf("  Fault detected          : %s\n",
               g_covtrk.fault_detected ? "YES" : "NO");
        printf("  Recovery attempted      : %s\n",
               g_covtrk.recovery_attempted ? "YES" : "NO");
        printf("  Recovered               : %s\n",
               g_covtrk.recovered ? "YES" : "NO");
    }
    printf("\n");
}

/* =========================================================================
 * CSV export — per-butterfly rows
 * ========================================================================= */

void covtrk_write_csv_rows(FILE *fp, bool write_header) {
    if (!fp) return;
    covtrk_finalize();

    if (write_header) {
        fprintf(fp,
            "experiment_id,configuration,implementation,"
            "direction,stage,butterfly_id,"
            "expected,executed,execution_count,monitored,monitoring_count,"
            "fault_injected,fault_type,fault_detected,"
            "recovery_attempted,recovered,output_correct\n");
    }

    for (unsigned op_id = 0; op_id < COVTRK_UNIQUE_OPS; op_id++) {
        unsigned dir, layer, b_idx;
        covtrk_decode_op_id(op_id, &dir, &layer, &b_idx);

        bool executed  = covtrk_bitmap_get(g_covtrk.executed_bitmap,  op_id);
        bool monitored = covtrk_bitmap_get(g_covtrk.monitored_bitmap, op_id);
        uint16_t ec = g_covtrk.counters[op_id].exec_count;
        uint16_t mc = g_covtrk.counters[op_id].monitor_count;

        /* Fault fields: only mark for the specific faulted butterfly */
        bool fi = g_covtrk.fault_injected &&
                  g_covtrk.fault_dir == dir &&
                  g_covtrk.fault_layer == layer &&
                  g_covtrk.fault_b_idx == b_idx;

        fprintf(fp,
            "%s,%s,%s,%s,%u,%u,"
            "1,%d,%u,%d,%u,"
            "%d,%s,%d,"
            "%d,%d,%d\n",
            g_covtrk.experiment_id,
            g_covtrk.configuration,
            g_covtrk.implementation,
            dir == COVTRK_DIR_FORWARD ? "forward" : "inverse",
            layer, b_idx,
            /* expected=1 always (all 1,792 unique ops are expected) */
            (int)executed, (unsigned)ec,
            (int)monitored, (unsigned)mc,
            (int)fi,
            fi ? g_covtrk.fault_type : "NONE",
            (int)(fi ? g_covtrk.fault_detected       : false),
            (int)(fi ? g_covtrk.recovery_attempted   : false),
            (int)(fi ? g_covtrk.recovered            : false),
            (int)g_covtrk.output_correct);
    }
}

/* =========================================================================
 * CSV export — summary row
 * ========================================================================= */

void covtrk_write_summary_row(FILE *fp, bool write_header) {
    if (!fp) return;
    covtrk_finalize();

    if (write_header) {
        fprintf(fp,
            "experiment_id,configuration,implementation,"
            "expected_unique_ops,unique_executed,unique_monitored,"
            "total_exec_events,total_monitor_events,"
            "forward_exec_events,inverse_exec_events,"
            "forward_monitor_events,inverse_monitor_events,"
            "execution_coverage_pct,monitoring_coverage_pct,"
            "expected_monitoring_coverage_pct,"
            "executed_not_monitored,not_executed,"
            "total_duplicated_ops,total_duplicate_events,"
            "fault_injected,fault_type,fault_detected,"
            "recovery_attempted,recovered,output_correct\n");
    }

    unsigned expected = COVTRK_UNIQUE_OPS;
    double exec_cov = (expected > 0)
        ? (100.0 * g_covtrk.unique_executed) / expected : 0.0;
    double mon_cov = (g_covtrk.unique_executed > 0)
        ? (100.0 * g_covtrk.unique_monitored) / g_covtrk.unique_executed : 0.0;
    double exp_mon_cov = (expected > 0)
        ? (100.0 * g_covtrk.unique_monitored) / expected : 0.0;

    unsigned exec_not_mon = 0, dup_ops = 0;
    uint32_t dup_events = 0;
    for (unsigned i = 0; i < COVTRK_UNIQUE_OPS; i++) {
        if (covtrk_bitmap_get(g_covtrk.executed_bitmap, i) &&
            !covtrk_bitmap_get(g_covtrk.monitored_bitmap, i)) {
            exec_not_mon++;
        }
        if (g_covtrk.counters[i].exec_count > 1) {
            dup_ops++;
            dup_events += (uint32_t)(g_covtrk.counters[i].exec_count - 1);
        }
    }
    unsigned not_exec = expected - g_covtrk.unique_executed;

    fprintf(fp,
        "%s,%s,%s,"
        "%u,%u,%u,"
        "%u,%u,"
        "%u,%u,"
        "%u,%u,"
        "%.4f,%.4f,%.4f,"
        "%u,%u,"
        "%u,%u,"
        "%d,%s,%d,"
        "%d,%d,%d\n",
        g_covtrk.experiment_id,
        g_covtrk.configuration,
        g_covtrk.implementation,
        expected,
        g_covtrk.unique_executed,
        g_covtrk.unique_monitored,
        g_covtrk.total_exec_events,
        g_covtrk.total_monitor_events,
        g_covtrk.total_forward_exec,
        g_covtrk.total_inverse_exec,
        g_covtrk.total_forward_monitor,
        g_covtrk.total_inverse_monitor,
        exec_cov, mon_cov, exp_mon_cov,
        exec_not_mon, not_exec,
        dup_ops, dup_events,
        (int)g_covtrk.fault_injected,
        g_covtrk.fault_injected ? g_covtrk.fault_type : "NONE",
        (int)g_covtrk.fault_detected,
        (int)g_covtrk.recovery_attempted,
        (int)g_covtrk.recovered,
        (int)g_covtrk.output_correct);
}

/* =========================================================================
 * Independent validation — expected set builder
 * ========================================================================= */

unsigned covtrk_build_expected_set(uint8_t out_bitmap[COVTRK_BITMAP_BYTES]) {
    /* This function is intentionally separate from the instrumentation path.
     * It derives the expected set purely from the NTT algorithm structure:
     * two directions × seven layers × 128 butterflies per layer.
     * It does NOT call any covtrk_record_* functions. */

    memset(out_bitmap, 0, COVTRK_BITMAP_BYTES);
    unsigned count = 0;

    for (unsigned dir = 0; dir < COVTRK_N_DIRECTIONS; dir++) {
        for (unsigned layer = 1; layer <= COVTRK_N_LAYERS; layer++) {
            /* Verify loop bounds match NTT structure:
             * In NTT layer L, len = N >> L = 256 >> L
             * Number of blocks = N / (2*len) = 2^(L-1)
             * Butterflies per block = len
             * Total butterflies per layer = blocks * len = 128 (constant for all L) */
            for (unsigned b_idx = 0; b_idx < COVTRK_N_BUTTERFLIES; b_idx++) {
                unsigned op_id = covtrk_op_id(dir, layer, b_idx);
                if (op_id < COVTRK_UNIQUE_OPS) {
                    out_bitmap[op_id / 8] |= (uint8_t)(1u << (op_id % 8));
                    count++;
                }
            }
        }
    }
    return count;
}

void covtrk_validate_coverage(const uint8_t expected_bm[COVTRK_BITMAP_BYTES],
                               const uint8_t executed_bm[COVTRK_BITMAP_BYTES],
                               unsigned *out_missing,
                               unsigned *out_extra) {
    unsigned missing = 0, extra = 0;
    for (unsigned i = 0; i < COVTRK_UNIQUE_OPS; i++) {
        bool exp = (expected_bm[i/8] >> (i%8)) & 1u;
        bool exe = (executed_bm[i/8] >> (i%8)) & 1u;
        if (exp && !exe) missing++;
        if (exe && !exp) extra++;
    }
    if (out_missing) *out_missing = missing;
    if (out_extra)   *out_extra   = extra;
}
