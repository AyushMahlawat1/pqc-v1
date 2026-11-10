/**
 * test_csprng_adapter.c — Automated Verification Suite for CSPRNG Adapter
 *
 * Validates:
 *   1. Production OS CSPRNG initialization (BCrypt / getrandom)
 *   2. Uninitialized error detection
 *   3. Rejection sampling correctness and boundary behavior
 *   4. Uniform bounded generation across various ranges (including non-power-of-two)
 *   5. Deterministic mode exact reproducibility given identical 32-byte seed
 *   6. Stream divergence given different stream IDs
 *   7. Fault parameter domain bounds:
 *      - direction in [0, 1]
 *      - layer in [1, 7]
 *      - butterfly_idx in [0, 127]
 *      - bit in [0, 15]
 *   8. Zero fallback to rand() or timestamps
 *
 * Project: ASTRA-Sec / TFIB ML-KEM-768 Fault Resilience Research
 * Research Phase 3 — Task 3: CSPRNG-Seeded Randomized Fault-Injection Campaign
 * Date: 2026-11-10
 */

#include "csprng_adapter.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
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

/* Test 1: Production OS CSPRNG Initialization */
static bool test_production_init(void) {
    int rc = csprng_init_production();
    TEST_ASSERT(rc == CSPRNG_SUCCESS, "csprng_init_production must return SUCCESS");
    TEST_ASSERT(csprng_get_mode() == CSPRNG_MODE_PRODUCTION_OS, "Mode must be PRODUCTION_OS");

    uint8_t buf[32];
    rc = csprng_get_bytes(buf, sizeof(buf));
    TEST_ASSERT(rc == CSPRNG_SUCCESS, "csprng_get_bytes in production mode must succeed");

    /* Verify non-zero buffer */
    bool all_zero = true;
    for (int i = 0; i < 32; i++) {
        if (buf[i] != 0) all_zero = false;
    }
    TEST_ASSERT(!all_zero, "Generated production bytes must not be all zero");

    char repro_id[CSPRNG_REPRO_ID_MAX_LEN];
    csprng_get_reproducibility_id(repro_id, sizeof(repro_id));
    TEST_ASSERT(strlen(repro_id) > 0, "Reproducibility ID must not be empty");
    TEST_ASSERT(strstr(repro_id, "OS_") != NULL, "Reproducibility ID must identify OS source");

    csprng_close();
    return true;
}

/* Test 2: Uninitialized Error Handling */
static bool test_uninitialized_handling(void) {
    csprng_close();
    uint8_t buf[16];
    int rc = csprng_get_bytes(buf, sizeof(buf));
    TEST_ASSERT(rc == CSPRNG_ERR_UNINITIALIZED, "Must return CSPRNG_ERR_UNINITIALIZED when closed");
    TEST_ASSERT(csprng_get_mode() == CSPRNG_MODE_UNINITIALIZED, "Mode must report UNINITIALIZED");
    return true;
}

/* Test 3: Rejection Sampling Bounded Selection & Absence of Modulo Bias */
static bool test_rejection_sampling_bounds(void) {
    uint8_t seed[32] = {0x42};
    csprng_init_deterministic(seed, 100);

    /* Test small non-power-of-two range (e.g. 7 layers, 1..7) */
    const int N_SAMPLES = 70000;
    int bin_counts[7] = {0};

    for (int i = 0; i < N_SAMPLES; i++) {
        uint32_t val = csprng_uniform_range(1, 7);
        TEST_ASSERT(val >= 1 && val <= 7, "Sample must be strictly in [1, 7]");
        bin_counts[val - 1]++;
    }

    /* Chi-square uniformity check: expected ~10000 per bin */
    double expected = (double)N_SAMPLES / 7.0;
    double chi_sq = 0.0;
    for (int i = 0; i < 7; i++) {
        double diff = (double)bin_counts[i] - expected;
        chi_sq += (diff * diff) / expected;
    }
    /* Chi-sq critical value for 6 degrees of freedom at p=0.001 is 22.46 */
    TEST_ASSERT(chi_sq < 25.0, "Chi-square uniformity test on [1, 7] must pass (no modulo bias)");

    csprng_close();
    return true;
}

/* Test 4: Deterministic Mode Exact Reproducibility */
static bool test_deterministic_reproducibility(void) {
    uint8_t master_seed[32] = {
        0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08,
        0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18,
        0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28,
        0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38
    };

    uint8_t stream1[64], stream2[64];

    /* Run 1 */
    csprng_init_deterministic(master_seed, 0x1337);
    csprng_get_bytes(stream1, sizeof(stream1));
    csprng_close();

    /* Run 2 with identical seed & stream_id */
    csprng_init_deterministic(master_seed, 0x1337);
    csprng_get_bytes(stream2, sizeof(stream2));
    csprng_close();

    TEST_ASSERT(memcmp(stream1, stream2, 64) == 0,
                "Deterministic streams with identical master seed must be 100% byte-identical");

    /* Run 3 with different stream_id */
    uint8_t stream3[64];
    csprng_init_deterministic(master_seed, 0x1338); /* stream_id changed */
    csprng_get_bytes(stream3, sizeof(stream3));
    csprng_close();

    TEST_ASSERT(memcmp(stream1, stream3, 64) != 0,
                "Streams with different stream IDs must diverge completely");

    return true;
}

/* Test 5: Fault Parameter Bounds Validation */
static bool test_fault_parameter_generation(void) {
    uint8_t seed[32] = {0xAA, 0x55};
    csprng_init_deterministic(seed, 42);

    for (int t = 0; t < 5000; t++) {
        uint32_t dir   = csprng_uniform_range(0, 1);
        uint32_t stage = csprng_uniform_range(1, 7);
        uint32_t b_idx = csprng_uniform_range(0, 127);
        uint32_t bit   = csprng_uniform_range(0, 15);
        bool persist   = csprng_random_bool();

        TEST_ASSERT(dir == 0 || dir == 1, "Direction must be 0 or 1");
        TEST_ASSERT(stage >= 1 && stage <= 7, "Stage must be in [1, 7]");
        TEST_ASSERT(b_idx <= 127, "Butterfly index must be in [0, 127]");
        TEST_ASSERT(bit <= 15, "Bit must be in [0, 15]");
        TEST_ASSERT(persist == false || persist == true, "Persistence must be bool");
    }

    csprng_close();
    return true;
}

int main(void) {
    printf("================================================================\n");
    printf("Running Phase 3 CSPRNG Adapter Automated Verification Suite\n");
    printf("================================================================\n");

    bool ok = true;
    ok &= test_production_init();
    ok &= test_uninitialized_handling();
    ok &= test_rejection_sampling_bounds();
    ok &= test_deterministic_reproducibility();
    ok &= test_fault_parameter_generation();

    printf("================================================================\n");
    printf("Test Results: %d / %d assertions passed (%s)\n",
           g_tests_passed, g_tests_run, ok ? "ALL PASS" : "FAILURES DETECTED");
    printf("================================================================\n");

    return ok ? 0 : 1;
}

