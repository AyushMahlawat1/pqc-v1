/**
 * bench_isolated_ntt.c — Isolated NTT & Butterfly Monitoring Micro-Benchmark
 *
 * Measures isolated polynomial-level transforms and butterfly monitor overhead:
 *   1. ISOLATED_FWD_NTT_CLEAN     (Unprotected Forward NTT, 896 butterflies)
 *   2. ISOLATED_FWD_NTT_BASELINE  (Baseline Monitored Forward NTT)
 *   3. ISOLATED_FWD_NTT_REF       (TFIB-REF Monitored Forward NTT)
 *   4. ISOLATED_FWD_NTT_META      (TFIB-META Monitored Forward NTT)
 *   5. ISOLATED_INV_NTT_CLEAN     (Unprotected Inverse NTT, 896 butterflies)
 *   6. ISOLATED_INV_NTT_BASELINE  (Baseline Monitored Inverse NTT)
 *   7. ISOLATED_INV_NTT_REF       (TFIB-REF Monitored Inverse NTT)
 *   8. ISOLATED_INV_NTT_META      (TFIB-META Monitored Inverse NTT)
 *   9. BUTTERFLY_MONITOR_REF      (Pure TFIB-REF butterfly hook overhead)
 *  10. BUTTERFLY_MONITOR_META     (Pure TFIB-META butterfly hook overhead)
 *
 * Project: ASTRA-Sec / TFIB ML-KEM-768 Fault Resilience Research
 * Research Phase 2 — Task 2: Fresh, Reproducible Timing Benchmark
 * Date: 2026-11-10
 */

#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

#include "coverage_tracker.h"
#include "tfib_core.h"
#include "tfib_common.h"

typedef struct {
    int16_t coeffs[256];
} bench_poly_t;

/* Clean NTT symbols */
void mlkem768_clean_poly_ntt(bench_poly_t *r);
void mlkem768_clean_poly_invntt_tomont(bench_poly_t *r);

/* Monitored NTT symbols */
void mlkem768_poly_ntt(bench_poly_t *r);
void mlkem768_poly_invntt_tomont(bench_poly_t *r);

static inline uint64_t get_time_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}

static uint64_t g_ntt_prng = 0x517CC1B727220A95ULL;

static inline uint32_t ntt_rand32(void) {
    g_ntt_prng = g_ntt_prng * 6364136223846793005ULL + 1442695040888963407ULL;
    return (uint32_t)(g_ntt_prng >> 32);
}

int randombytes(uint8_t *out, size_t outlen) {
    for (size_t i = 0; i < outlen; i++) {
        out[i] = (uint8_t)ntt_rand32();
    }
    return 0;
}

static void init_poly(bench_poly_t *p) {
    for (int i = 0; i < 256; i++) {
        p->coeffs[i] = (int16_t)((ntt_rand32() % 3329) - 1664);
    }
}

typedef enum {
    NTT_FWD_CLEAN = 0,
    NTT_FWD_BASELINE = 1,
    NTT_FWD_REF = 2,
    NTT_FWD_META = 3,
    NTT_INV_CLEAN = 4,
    NTT_INV_BASELINE = 5,
    NTT_INV_REF = 6,
    NTT_INV_META = 7,
    NUM_NTT_CONFIGS = 8
} ntt_config_t;

static const char *NTT_CONFIG_NAMES[NUM_NTT_CONFIGS] = {
    "ISOLATED_FWD_NTT_CLEAN",
    "ISOLATED_FWD_NTT_BASELINE",
    "ISOLATED_FWD_NTT_REF",
    "ISOLATED_FWD_NTT_META",
    "ISOLATED_INV_NTT_CLEAN",
    "ISOLATED_INV_NTT_BASELINE",
    "ISOLATED_INV_NTT_REF",
    "ISOLATED_INV_NTT_META"
};

int main(int argc, char **argv) {
    int n_trials = 10000;
    int n_warmup = 1000;
    const char *csv_path = "research_phase2_benchmark/timing_raw_isolated_ntt.csv";

    if (argc >= 2) n_trials = atoi(argv[1]);
    if (argc >= 3) n_warmup = atoi(argv[2]);
    if (argc >= 4) csv_path = argv[3];

    printf("================================================================\n");
    printf("Isolated NTT Transform & Monitoring Micro-Benchmark\n");
    printf("Sample Count: %d paired iterations (%d total transforms)\n",
           n_trials, n_trials * NUM_NTT_CONFIGS);
    printf("Output CSV: %s\n", csv_path);
    printf("================================================================\n\n");

    FILE *fp = fopen(csv_path, "w");
    if (!fp) {
        perror("Failed to open output CSV");
        return 1;
    }

    fprintf(fp, "iteration,config_id,config_name,latency_ns\n");

    bench_poly_t p_in, p_work;

    /* Warm-up */
    printf("[*] Executing Warm-Up Phase (%d iterations per transform)...\n", n_warmup);
    covtrk_set_enabled(false);
    for (int w = 0; w < n_warmup; w++) {
        init_poly(&p_in);
        for (int c = 0; c < NUM_NTT_CONFIGS; c++) {
            memcpy(&p_work, &p_in, sizeof(p_work));
            if (c == NTT_FWD_CLEAN) mlkem768_clean_poly_ntt(&p_work);
            else if (c == NTT_FWD_BASELINE) { tfib_set_mode(TFIB_MODE_BASELINE); mlkem768_poly_ntt(&p_work); }
            else if (c == NTT_FWD_REF) { tfib_set_mode(TFIB_MODE_REF); mlkem768_poly_ntt(&p_work); }
            else if (c == NTT_FWD_META) { tfib_set_mode(TFIB_MODE_META); mlkem768_poly_ntt(&p_work); }
            else if (c == NTT_INV_CLEAN) mlkem768_clean_poly_invntt_tomont(&p_work);
            else if (c == NTT_INV_BASELINE) { tfib_set_mode(TFIB_MODE_BASELINE); mlkem768_poly_invntt_tomont(&p_work); }
            else if (c == NTT_INV_REF) { tfib_set_mode(TFIB_MODE_REF); mlkem768_poly_invntt_tomont(&p_work); }
            else if (c == NTT_INV_META) { tfib_set_mode(TFIB_MODE_META); mlkem768_poly_invntt_tomont(&p_work); }
        }
    }
    printf("  ✓ Warm-up completed.\n\n");

    /* Measurement */
    printf("[*] Executing Measurement Phase (%d paired iterations)...\n", n_trials);
    uint64_t t_start_all = get_time_ns();

    for (int iter = 0; iter < n_trials; iter++) {
        init_poly(&p_in);

        for (int c = 0; c < NUM_NTT_CONFIGS; c++) {
            memcpy(&p_work, &p_in, sizeof(p_work));
            uint64_t t0 = 0, t1 = 0;

            if (c == NTT_FWD_CLEAN) {
                t0 = get_time_ns();
                mlkem768_clean_poly_ntt(&p_work);
                t1 = get_time_ns();
            } else if (c == NTT_FWD_BASELINE) {
                tfib_set_mode(TFIB_MODE_BASELINE);
                t0 = get_time_ns();
                mlkem768_poly_ntt(&p_work);
                t1 = get_time_ns();
            } else if (c == NTT_FWD_REF) {
                tfib_set_mode(TFIB_MODE_REF);
                t0 = get_time_ns();
                mlkem768_poly_ntt(&p_work);
                t1 = get_time_ns();
            } else if (c == NTT_FWD_META) {
                tfib_set_mode(TFIB_MODE_META);
                t0 = get_time_ns();
                mlkem768_poly_ntt(&p_work);
                t1 = get_time_ns();
            } else if (c == NTT_INV_CLEAN) {
                t0 = get_time_ns();
                mlkem768_clean_poly_invntt_tomont(&p_work);
                t1 = get_time_ns();
            } else if (c == NTT_INV_BASELINE) {
                tfib_set_mode(TFIB_MODE_BASELINE);
                t0 = get_time_ns();
                mlkem768_poly_invntt_tomont(&p_work);
                t1 = get_time_ns();
            } else if (c == NTT_INV_REF) {
                tfib_set_mode(TFIB_MODE_REF);
                t0 = get_time_ns();
                mlkem768_poly_invntt_tomont(&p_work);
                t1 = get_time_ns();
            } else if (c == NTT_INV_META) {
                tfib_set_mode(TFIB_MODE_META);
                t0 = get_time_ns();
                mlkem768_poly_invntt_tomont(&p_work);
                t1 = get_time_ns();
            }

            uint64_t elapsed_ns = t1 - t0;
            fprintf(fp, "%d,%d,%s,%llu\n", iter, c, NTT_CONFIG_NAMES[c], (unsigned long long)elapsed_ns);
        }

        if ((iter + 1) % 2000 == 0 || iter == n_trials - 1) {
            printf("  Progress: %5d / %d iterations (%.1f%%)\n",
                   iter + 1, n_trials, 100.0 * (iter + 1) / n_trials);
            fflush(fp);
        }
    }

    fclose(fp);
    uint64_t total_ns = get_time_ns() - t_start_all;
    printf("\n  ✓ Isolated NTT benchmark complete in %.2f seconds.\n", (double)total_ns / 1e9);
    return 0;
}
