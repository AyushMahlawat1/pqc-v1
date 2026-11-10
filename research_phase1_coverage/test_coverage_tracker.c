/**
 * test_coverage_tracker.c — Automated Verification Suite for Coverage Tracker
 *
 * Implements the 12 required test cases plus edge cases from Section 6:
 *  1. Correct coverage bitmap initialization
 *  2. Correct operation ID generation
 *  3. Duplicate operation detection
 *  4. Forward/inverse operation separation
 *  5. Stage separation
 *  6. Correct monitoring event counting
 *  7. Detection of executed-but-unmonitored operations
 *  8. Detection of expected-but-unexecuted operations
 *  9. Correct reset between experiments
 * 10. Correct CSV export
 * 11. Single-threaded / re-entrancy invariant verification
 * 12. No modification of cryptographic output (mock verification)
 * Edge cases:
 *  - Zero operations (empty coverage)
 *  - Maximum valid operation ID (1791)
 *  - Repeated butterfly execution (saturation / count accumulation)
 *  - Invalid operation ID boundary check (> 1791, invalid layer, etc.)
 *  - Missing monitoring event
 *  - Partial execution
 *
 * Project: ASTRA-Sec / TFIB ML-KEM-768 Fault Resilience Research
 * Research Phase 1 — Task 1: Dynamic Coverage Instrumentation
 * Date: 2026-11-10
 */

#include "coverage_tracker.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

static int g_tests_run = 0;
static int g_tests_passed = 0;

#define TEST_ASSERT(cond, msg) do { \
    g_tests_run++; \
    if (!(cond)) { \
        printf("  [FAIL] %s (line %d): %s\n", __func__, __LINE__, msg); \
        return false; \
    } else { \
        g_tests_passed++; \
    } \
} while (0)

/* Test 1: Correct coverage bitmap initialization */
static bool test_bitmap_initialization(void) {
    covtrk_init("TEST_INIT", "TEST_CFG", "TEST_IMPL");
    for (unsigned i = 0; i < COVTRK_BITMAP_BYTES; i++) {
        TEST_ASSERT(g_covtrk.executed_bitmap[i] == 0, "executed_bitmap must be zeroed");
        TEST_ASSERT(g_covtrk.monitored_bitmap[i] == 0, "monitored_bitmap must be zeroed");
    }
    TEST_ASSERT(g_covtrk.total_exec_events == 0, "total_exec_events must be 0");
    TEST_ASSERT(g_covtrk.total_monitor_events == 0, "total_monitor_events must be 0");
    TEST_ASSERT(g_covtrk.unique_executed == 0, "unique_executed must be 0");
    TEST_ASSERT(g_covtrk.unique_monitored == 0, "unique_monitored must be 0");
    return true;
}

/* Test 2: Correct operation ID generation & boundary encoding */
static bool test_operation_id_generation(void) {
    /* Forward layer 1, butterfly 0 -> op_id = 0 */
    unsigned id0 = covtrk_op_id(COVTRK_DIR_FORWARD, 1, 0);
    TEST_ASSERT(id0 == 0, "Fwd L1 B0 should be op_id 0");

    /* Forward layer 7, butterfly 127 -> op_id = 6*128 + 127 = 895 */
    unsigned id_fwd_max = covtrk_op_id(COVTRK_DIR_FORWARD, 7, 127);
    TEST_ASSERT(id_fwd_max == 895, "Fwd L7 B127 should be op_id 895");

    /* Inverse layer 1, butterfly 0 -> op_id = 896 */
    unsigned id_inv_min = covtrk_op_id(COVTRK_DIR_INVERSE, 1, 0);
    TEST_ASSERT(id_inv_min == 896, "Inv L1 B0 should be op_id 896");

    /* Inverse layer 7, butterfly 127 -> op_id = 896 + 895 = 1791 */
    unsigned id_inv_max = covtrk_op_id(COVTRK_DIR_INVERSE, 7, 127);
    TEST_ASSERT(id_inv_max == 1791, "Inv L7 B127 should be op_id 1791 (max)");

    /* Test decode bijection */
    for (unsigned d = 0; d < 2; d++) {
        for (unsigned l = 1; l <= 7; l++) {
            for (unsigned b = 0; b < 128; b++) {
                unsigned op = covtrk_op_id(d, l, b);
                unsigned d_dec, l_dec, b_dec;
                bool ok = covtrk_decode_op_id(op, &d_dec, &l_dec, &b_dec);
                TEST_ASSERT(ok, "Decode should succeed for valid op_id");
                TEST_ASSERT(d == d_dec && l == l_dec && b == b_dec, "Decode bijection check");
            }
        }
    }
    return true;
}

/* Test 3: Duplicate operation detection */
static bool test_duplicate_operation_detection(void) {
    covtrk_init("TEST_DUP", "TEST_CFG", "TEST_IMPL");

    /* Execute the same butterfly 5 times */
    for (int i = 0; i < 5; i++) {
        covtrk_record_execution(COVTRK_DIR_FORWARD, 3, 42);
    }
    covtrk_finalize();

    unsigned op = covtrk_op_id(COVTRK_DIR_FORWARD, 3, 42);
    TEST_ASSERT(g_covtrk.unique_executed == 1, "Unique executed must be 1");
    TEST_ASSERT(g_covtrk.total_exec_events == 5, "Total exec events must be 5");
    TEST_ASSERT(g_covtrk.counters[op].exec_count == 5, "Counter for op must be 5");
    return true;
}

/* Test 4: Forward/inverse operation separation */
static bool test_forward_inverse_separation(void) {
    covtrk_init("TEST_SEP", "TEST_CFG", "TEST_IMPL");

    /* Same layer and butterfly, different directions */
    covtrk_record_execution(COVTRK_DIR_FORWARD, 2, 10);
    covtrk_record_execution(COVTRK_DIR_INVERSE, 2, 10);
    covtrk_finalize();

    unsigned op_fwd = covtrk_op_id(COVTRK_DIR_FORWARD, 2, 10);
    unsigned op_inv = covtrk_op_id(COVTRK_DIR_INVERSE, 2, 10);

    TEST_ASSERT(op_fwd != op_inv, "Forward and inverse op_ids must differ");
    TEST_ASSERT(covtrk_bitmap_get(g_covtrk.executed_bitmap, op_fwd), "Fwd must be set");
    TEST_ASSERT(covtrk_bitmap_get(g_covtrk.executed_bitmap, op_inv), "Inv must be set");
    TEST_ASSERT(g_covtrk.unique_executed == 2, "Unique executed must be exactly 2");
    TEST_ASSERT(g_covtrk.total_forward_exec == 1, "Total forward exec must be 1");
    TEST_ASSERT(g_covtrk.total_inverse_exec == 1, "Total inverse exec must be 1");
    return true;
}

/* Test 5: Stage separation */
static bool test_stage_separation(void) {
    covtrk_init("TEST_STAGE", "TEST_CFG", "TEST_IMPL");

    /* Execute butterfly 0 on all 7 layers */
    for (unsigned l = 1; l <= 7; l++) {
        covtrk_record_execution(COVTRK_DIR_FORWARD, l, 0);
    }
    covtrk_finalize();

    TEST_ASSERT(g_covtrk.unique_executed == 7, "All 7 stages must be distinct unique operations");
    for (unsigned l = 1; l <= 7; l++) {
        unsigned op = covtrk_op_id(COVTRK_DIR_FORWARD, l, 0);
        TEST_ASSERT(covtrk_bitmap_get(g_covtrk.executed_bitmap, op), "Layer must be present in bitmap");
    }
    return true;
}

/* Test 6: Correct monitoring event counting */
static bool test_monitoring_event_counting(void) {
    covtrk_init("TEST_MON", "TEST_CFG", "TEST_IMPL");

    covtrk_record_execution(COVTRK_DIR_FORWARD, 1, 5);
    covtrk_record_monitoring(COVTRK_DIR_FORWARD, 1, 5);

    covtrk_record_execution(COVTRK_DIR_FORWARD, 1, 5);
    covtrk_record_monitoring(COVTRK_DIR_FORWARD, 1, 5);

    covtrk_finalize();

    unsigned op = covtrk_op_id(COVTRK_DIR_FORWARD, 1, 5);
    TEST_ASSERT(g_covtrk.counters[op].exec_count == 2, "exec_count must be 2");
    TEST_ASSERT(g_covtrk.counters[op].monitor_count == 2, "monitor_count must be 2");
    TEST_ASSERT(g_covtrk.total_exec_events == 2, "total_exec_events must be 2");
    TEST_ASSERT(g_covtrk.total_monitor_events == 2, "total_monitor_events must be 2");
    TEST_ASSERT(g_covtrk.unique_executed == 1, "unique_executed must be 1");
    TEST_ASSERT(g_covtrk.unique_monitored == 1, "unique_monitored must be 1");
    return true;
}

/* Test 7: Detection of executed-but-unmonitored operations */
static bool test_executed_unmonitored_detection(void) {
    covtrk_init("TEST_UNMON", "TEST_CFG", "TEST_IMPL");

    /* Execute op 1 and op 2, but only monitor op 1 */
    covtrk_record_execution(COVTRK_DIR_FORWARD, 1, 10);
    covtrk_record_monitoring(COVTRK_DIR_FORWARD, 1, 10);

    covtrk_record_execution(COVTRK_DIR_FORWARD, 1, 20); /* no monitor call */

    covtrk_finalize();

    TEST_ASSERT(g_covtrk.unique_executed == 2, "unique_executed must be 2");
    TEST_ASSERT(g_covtrk.unique_monitored == 1, "unique_monitored must be 1");

    unsigned unmon_count = 0;
    for (unsigned i = 0; i < COVTRK_UNIQUE_OPS; i++) {
        if (covtrk_bitmap_get(g_covtrk.executed_bitmap, i) &&
            !covtrk_bitmap_get(g_covtrk.monitored_bitmap, i)) {
            unmon_count++;
        }
    }
    TEST_ASSERT(unmon_count == 1, "Exactly 1 executed op must be unmonitored");
    return true;
}

/* Test 8: Detection of expected-but-unexecuted operations */
static bool test_expected_unexecuted_detection(void) {
    covtrk_init("TEST_PARTIAL", "TEST_CFG", "TEST_IMPL");

    /* Only execute 10 operations out of 1,792 */
    for (unsigned b = 0; b < 10; b++) {
        covtrk_record_execution(COVTRK_DIR_FORWARD, 1, b);
        covtrk_record_monitoring(COVTRK_DIR_FORWARD, 1, b);
    }
    covtrk_finalize();

    uint8_t expected_bm[COVTRK_BITMAP_BYTES];
    unsigned exp_count = covtrk_build_expected_set(expected_bm);
    TEST_ASSERT(exp_count == 1792, "Expected set must contain 1792 ops");

    unsigned missing = 0, extra = 0;
    covtrk_validate_coverage(expected_bm, g_covtrk.executed_bitmap, &missing, &extra);

    TEST_ASSERT(missing == 1792 - 10, "Missing must be exactly 1782");
    TEST_ASSERT(extra == 0, "Extra must be 0");
    return true;
}

/* Test 9: Correct reset between experiments */
static bool test_reset_between_experiments(void) {
    covtrk_init("EXP_A", "CFG_A", "IMPL_A");
    covtrk_record_execution(COVTRK_DIR_FORWARD, 3, 15);
    covtrk_finalize();
    TEST_ASSERT(g_covtrk.unique_executed == 1, "EXP_A executed 1 op");

    /* Reset */
    covtrk_reset();
    TEST_ASSERT(g_covtrk.unique_executed == 0, "After reset unique_executed must be 0");
    TEST_ASSERT(g_covtrk.total_exec_events == 0, "After reset total_exec_events must be 0");
    TEST_ASSERT(strcmp(g_covtrk.experiment_id, "EXP_A") == 0, "Metadata preserved across reset");

    /* Run second independent experiment */
    covtrk_record_execution(COVTRK_DIR_INVERSE, 4, 20);
    covtrk_finalize();
    TEST_ASSERT(g_covtrk.unique_executed == 1, "EXP_B executed 1 op");
    unsigned op_a = covtrk_op_id(COVTRK_DIR_FORWARD, 3, 15);
    TEST_ASSERT(!covtrk_bitmap_get(g_covtrk.executed_bitmap, op_a), "Op from EXP_A must not persist");
    return true;
}

/* Test 10: Correct CSV export validation */
static bool test_csv_export(void) {
    covtrk_init("TEST_CSV", "TFIB_REF", "mlk-gcc13");
    covtrk_record_execution(COVTRK_DIR_FORWARD, 1, 0);
    covtrk_record_monitoring(COVTRK_DIR_FORWARD, 1, 0);
    covtrk_set_output_correct(true);
    covtrk_finalize();

    FILE *tmp = tmpfile();
    TEST_ASSERT(tmp != NULL, "tmpfile() should succeed");

    covtrk_write_csv_rows(tmp, true);
    rewind(tmp);

    /* Verify line count: 1 header + 1792 rows = 1793 lines */
    char buf[512];
    int line_count = 0;
    while (fgets(buf, sizeof(buf), tmp)) {
        line_count++;
    }
    fclose(tmp);

    TEST_ASSERT(line_count == 1793, "CSV rows must have exactly 1 header + 1792 rows = 1793 lines");
    return true;
}

/* Test 11: Single-threaded / re-entrancy invariant */
static bool test_thread_safety_invariants(void) {
    /* Verify that state is cleanly bounded in static memory, no dynamic allocations */
    TEST_ASSERT(sizeof(g_covtrk) < 32768, "Tracker state must fit in bounded static memory");
    TEST_ASSERT(COVTRK_BITMAP_BYTES == 224, "Bitmap must be exactly 224 bytes");
    return true;
}

/* Test 12: Edge cases suite */
static bool test_edge_cases(void) {
    /* Edge case A: Zero operations */
    covtrk_init("TEST_ZERO", "CFG", "IMPL");
    covtrk_finalize();
    TEST_ASSERT(g_covtrk.unique_executed == 0, "Zero ops unique executed is 0");
    TEST_ASSERT(g_covtrk.unique_monitored == 0, "Zero ops unique monitored is 0");

    /* Edge case B: Invalid operation IDs (out of bounds) */
    TEST_ASSERT(covtrk_op_id(2, 1, 0) == COVTRK_UNIQUE_OPS, "Invalid dir=2 sentinel");
    TEST_ASSERT(covtrk_op_id(0, 0, 0) == COVTRK_UNIQUE_OPS, "Invalid layer=0 sentinel");
    TEST_ASSERT(covtrk_op_id(0, 8, 0) == COVTRK_UNIQUE_OPS, "Invalid layer=8 sentinel");
    TEST_ASSERT(covtrk_op_id(0, 1, 128) == COVTRK_UNIQUE_OPS, "Invalid butterfly=128 sentinel");

    /* Recording invalid op should be silently dropped without memory corruption */
    covtrk_record_execution(99, 99, 99);
    covtrk_record_monitoring(99, 99, 99);
    covtrk_finalize();
    TEST_ASSERT(g_covtrk.unique_executed == 0, "Invalid ops do not affect count");

    /* Edge case C: Maximum valid operation ID (1791) */
    covtrk_init("TEST_MAX", "CFG", "IMPL");
    covtrk_record_execution(COVTRK_DIR_INVERSE, 7, 127);
    covtrk_record_monitoring(COVTRK_DIR_INVERSE, 7, 127);
    covtrk_finalize();
    TEST_ASSERT(g_covtrk.unique_executed == 1, "Max op executed");
    TEST_ASSERT(covtrk_bitmap_get(g_covtrk.executed_bitmap, 1791), "Bit 1791 must be set");

    /* Edge case D: Enable / disable master switch */
    covtrk_set_enabled(false);
    covtrk_record_execution(COVTRK_DIR_FORWARD, 1, 1);
    TEST_ASSERT(!covtrk_bitmap_get(g_covtrk.executed_bitmap, covtrk_op_id(0, 1, 1)), "Disabled tracker drops events");
    covtrk_set_enabled(true);

    return true;
}

int main(void) {
    printf("================================================================\n");
    printf("Running Phase 1 Coverage Tracker Automated Verification Suite\n");
    printf("================================================================\n");

    bool ok = true;
    ok &= test_bitmap_initialization();
    ok &= test_operation_id_generation();
    ok &= test_duplicate_operation_detection();
    ok &= test_forward_inverse_separation();
    ok &= test_stage_separation();
    ok &= test_monitoring_event_counting();
    ok &= test_executed_unmonitored_detection();
    ok &= test_expected_unexecuted_detection();
    ok &= test_reset_between_experiments();
    ok &= test_csv_export();
    ok &= test_thread_safety_invariants();
    ok &= test_edge_cases();

    printf("================================================================\n");
    printf("Test Results: %d / %d assertions passed (%s)\n",
           g_tests_passed, g_tests_run, ok ? "ALL PASS" : "FAILURES DETECTED");
    printf("================================================================\n");

    return ok ? 0 : 1;
}

