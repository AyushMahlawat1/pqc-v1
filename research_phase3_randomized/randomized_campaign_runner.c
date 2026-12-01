/**
 * randomized_campaign_runner.c — CSPRNG-Seeded Randomized Fault Campaign Runner
 *
 * Executes reproducible, OS-CSPRNG-seeded fault-injection campaigns over
 * NIST FIPS 203 ML-KEM-768 decapsulation comparing:
 *   - CLEAN (uninstrumented reference)
 *   - BASELINE (native arithmetic invariant monitor; Theorem 1 blind spot)
 *   - TFIB_REF (Strategy 1: independent dual-reference twiddle table)
 *   - TFIB_META (Strategy 2: precomputed bijective metadata integrity tags)
 *
 * Features:
 *   - OS CSPRNG via BCryptGenRandom (Windows) / getrandom (POSIX)
 *   - Deterministic SHAKE-256 test mode via --deterministic <64_hex_chars>
 *   - Unbiased rejection sampling across direction, stage (1..7),
 *     butterfly (0..127), and bit (0..15)
 *   - Clean FIPS 203 oracle (mlkem768_clean.o + fips202_ref_shake256)
 *   - Stateful checkpoint/resume every 100 trials
 *   - Duplicate trial ID and cryptographic seed collision detection
 *
 * Project: ASTRA-Sec / TFIB ML-KEM-768 Fault Resilience Research
 * Research Phase 3 — Task 3: CSPRNG-Seeded Randomized Fault-Injection Campaign
 */

#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

#if defined(_WIN32) || defined(_WIN64)
#include <windows.h>
#endif

#include "csprng_adapter.h"
#include "phase3_tfib_bridge.h"
#include "fips202_ref.h"

#define SS_BYTES 32
#define CT_BYTES 1088
#define SK_BYTES 2400
#define PK_BYTES 1184

#define MAX_CAMPAIGN_TRIALS 4096
#define CHECKPOINT_INTERVAL 100
#define CHECKPOINT_MAGIC    0x41535433U /* "AST3" */

/* Clean FIPS 203 reference oracle symbols (from mlkem768_clean.o) */
int mlkem768_clean_keypair_derand(uint8_t *pk, uint8_t *sk, const uint8_t *coins);
int mlkem768_clean_enc_derand(uint8_t *ct, uint8_t *ss, const uint8_t *pk, const uint8_t *coins);
int mlkem768_clean_dec(uint8_t *ss, const uint8_t *ct, const uint8_t *sk);

/* Monitored DUT symbol (from mlkem768_inst.o) */
int mlkem768_dec_monitored(uint8_t *ss, const uint8_t *ct, const uint8_t *sk, uint32_t *internal_status);

/* Satisfy residual symbol reference from object files; never used for campaign randomness */
int randombytes(uint8_t *out, size_t outlen) {
    for (size_t i = 0; i < outlen; i++) {
        out[i] = (uint8_t)(i ^ 0xA5u);
    }
    return 0;
}

/* =========================================================================
 * Monotonic High-Resolution Clock
 * ========================================================================= */

static uint64_t get_monotonic_ns(void) {
#if defined(_WIN32) || defined(_WIN64)
    static LARGE_INTEGER freq = {0};
    LARGE_INTEGER counter;
    if (freq.QuadPart == 0) {
        QueryPerformanceFrequency(&freq);
    }
    QueryPerformanceCounter(&counter);
    /* Convert cleanly without 64-bit overflow */
    uint64_t whole = (uint64_t)(counter.QuadPart / freq.QuadPart);
    uint64_t rem   = (uint64_t)(counter.QuadPart % freq.QuadPart);
    return whole * 1000000000ULL + (rem * 1000000000ULL) / (uint64_t)freq.QuadPart;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
#endif
}

/* =========================================================================
 * Campaign Schedule Definitions
 * ========================================================================= */

typedef enum {
    ARM_CLEAN = 0,
    ARM_BASELINE = 1,
    ARM_TFIB_REF = 2,
    ARM_TFIB_META = 3
} arm_config_t;

typedef enum {
    SUITE_CLEAN_CONTROL = 0,
    SUITE_OP_TWIDDLE_TRANSIENT,
    SUITE_OP_TWIDDLE_PERSISTENT,
    SUITE_REF_TWIDDLE_TRANSIENT,
    SUITE_REF_TWIDDLE_PERSISTENT,
    SUITE_META_TAG_TRANSIENT,
    SUITE_META_TAG_PERSISTENT,
    SUITE_SIMULTANEOUS_COMMON_MODE,
    SUITE_CHECKER_LOGIC_TRANSIENT,
    SUITE_CHECKER_LOGIC_PERSISTENT,
    SUITE_SHAM_CONTROL,
    SUITE_POSITIVE_SDC_CONTROL
} fault_suite_id_t;

typedef struct {
    uint16_t arm;
    uint16_t suite;
} trial_spec_t;

typedef struct {
    uint32_t magic;
    uint32_t total_trials;
    uint32_t completed_trials;
    uint32_t rng_mode;
    uint8_t  det_seed[CSPRNG_SEED_BYTES];
    uint64_t det_stream_id;
    uint64_t rng_bytes_consumed;
    char     campaign_id[64];
    char     output_csv[256];
    uint8_t  seen_bitmap[MAX_CAMPAIGN_TRIALS / 8];
    uint64_t seed_fingerprints[MAX_CAMPAIGN_TRIALS];
    trial_spec_t schedule[MAX_CAMPAIGN_TRIALS];
} campaign_checkpoint_t;

static const char *arm_name(arm_config_t arm) {
    switch (arm) {
        case ARM_CLEAN:     return "CLEAN";
        case ARM_BASELINE:  return "BASELINE";
        case ARM_TFIB_REF:  return "TFIB_REF";
        case ARM_TFIB_META: return "TFIB_META";
        default:            return "UNKNOWN";
    }
}

static const char *suite_name(fault_suite_id_t s) {
    switch (s) {
        case SUITE_CLEAN_CONTROL:            return "CLEAN_CONTROL";
        case SUITE_OP_TWIDDLE_TRANSIENT:     return "OP_TWIDDLE_TRANSIENT";
        case SUITE_OP_TWIDDLE_PERSISTENT:    return "OP_TWIDDLE_PERSISTENT";
        case SUITE_REF_TWIDDLE_TRANSIENT:    return "REF_TWIDDLE_TRANSIENT";
        case SUITE_REF_TWIDDLE_PERSISTENT:   return "REF_TWIDDLE_PERSISTENT";
        case SUITE_META_TAG_TRANSIENT:       return "META_TAG_TRANSIENT";
        case SUITE_META_TAG_PERSISTENT:      return "META_TAG_PERSISTENT";
        case SUITE_SIMULTANEOUS_COMMON_MODE: return "SIMULTANEOUS_COMMON_MODE";
        case SUITE_CHECKER_LOGIC_TRANSIENT:  return "CHECKER_LOGIC_TRANSIENT";
        case SUITE_CHECKER_LOGIC_PERSISTENT: return "CHECKER_LOGIC_PERSISTENT";
        case SUITE_SHAM_CONTROL:             return "SHAM_CONTROL";
        case SUITE_POSITIVE_SDC_CONTROL:     return "POSITIVE_SDC_CONTROL";
        default:                             return "UNKNOWN";
    }
}

static const char *suite_fault_type(fault_suite_id_t s) {
    switch (s) {
        case SUITE_CLEAN_CONTROL:            return "NONE";
        case SUITE_OP_TWIDDLE_TRANSIENT:
        case SUITE_OP_TWIDDLE_PERSISTENT:    return "BIT_FLIP_OP_ZETA";
        case SUITE_REF_TWIDDLE_TRANSIENT:
        case SUITE_REF_TWIDDLE_PERSISTENT:   return "BIT_FLIP_REF_ZETA";
        case SUITE_META_TAG_TRANSIENT:
        case SUITE_META_TAG_PERSISTENT:      return "BIT_FLIP_META_TAG";
        case SUITE_SIMULTANEOUS_COMMON_MODE: return "BIT_FLIP_SIMULTANEOUS_ZETA";
        case SUITE_CHECKER_LOGIC_TRANSIENT:
        case SUITE_CHECKER_LOGIC_PERSISTENT: return "COMPARATOR_FLIP";
        case SUITE_SHAM_CONTROL:             return "SHAM_ZERO_MASK";
        case SUITE_POSITIVE_SDC_CONTROL:     return "SYNTHETIC_SS_CORRUPTION";
        default:                             return "UNKNOWN";
    }
}

static tfib_fault_locus_t suite_to_locus(fault_suite_id_t s) {
    switch (s) {
        case SUITE_OP_TWIDDLE_TRANSIENT:
        case SUITE_OP_TWIDDLE_PERSISTENT:
        case SUITE_SHAM_CONTROL:             return TFIB_FAULT_OP_TWIDDLE;
        case SUITE_REF_TWIDDLE_TRANSIENT:
        case SUITE_REF_TWIDDLE_PERSISTENT:   return TFIB_FAULT_REF_TWIDDLE;
        case SUITE_META_TAG_TRANSIENT:
        case SUITE_META_TAG_PERSISTENT:      return TFIB_FAULT_META_TAG;
        case SUITE_SIMULTANEOUS_COMMON_MODE: return TFIB_FAULT_SIMULTANEOUS;
        case SUITE_CHECKER_LOGIC_TRANSIENT:
        case SUITE_CHECKER_LOGIC_PERSISTENT: return TFIB_FAULT_CHECKER_LOGIC;
        default:                             return TFIB_FAULT_NONE;
    }
}

static bool suite_is_persistent(fault_suite_id_t s) {
    return (s == SUITE_OP_TWIDDLE_PERSISTENT ||
            s == SUITE_REF_TWIDDLE_PERSISTENT ||
            s == SUITE_META_TAG_PERSISTENT ||
            s == SUITE_CHECKER_LOGIC_PERSISTENT);
}

static void add_quota(campaign_checkpoint_t *ckpt, arm_config_t arm, fault_suite_id_t suite, uint32_t count) {
    for (uint32_t i = 0; i < count; i++) {
        if (ckpt->total_trials >= MAX_CAMPAIGN_TRIALS) {
            fprintf(stderr, "FATAL: Exceeded MAX_CAMPAIGN_TRIALS\n");
            exit(1);
        }
        ckpt->schedule[ckpt->total_trials].arm = (uint16_t)arm;
        ckpt->schedule[ckpt->total_trials].suite = (uint16_t)suite;
        ckpt->total_trials++;
    }
}

static void build_schedule(campaign_checkpoint_t *ckpt, bool is_pilot) {
    ckpt->total_trials = 0;
    if (is_pilot) {
        /* Exact 100-trial pilot covering every config & suite */
        add_quota(ckpt, ARM_CLEAN,     SUITE_CLEAN_CONTROL,            4);
        add_quota(ckpt, ARM_BASELINE,  SUITE_CLEAN_CONTROL,            4);
        add_quota(ckpt, ARM_BASELINE,  SUITE_OP_TWIDDLE_TRANSIENT,     5);
        add_quota(ckpt, ARM_BASELINE,  SUITE_OP_TWIDDLE_PERSISTENT,    5);
        add_quota(ckpt, ARM_BASELINE,  SUITE_SIMULTANEOUS_COMMON_MODE, 5);
        add_quota(ckpt, ARM_BASELINE,  SUITE_CHECKER_LOGIC_TRANSIENT,  3);
        add_quota(ckpt, ARM_BASELINE,  SUITE_CHECKER_LOGIC_PERSISTENT, 3);
        add_quota(ckpt, ARM_BASELINE,  SUITE_SHAM_CONTROL,             2);
        add_quota(ckpt, ARM_BASELINE,  SUITE_POSITIVE_SDC_CONTROL,     2);

        add_quota(ckpt, ARM_TFIB_REF,  SUITE_CLEAN_CONTROL,            4);
        add_quota(ckpt, ARM_TFIB_REF,  SUITE_OP_TWIDDLE_TRANSIENT,     5);
        add_quota(ckpt, ARM_TFIB_REF,  SUITE_OP_TWIDDLE_PERSISTENT,    5);
        add_quota(ckpt, ARM_TFIB_REF,  SUITE_REF_TWIDDLE_TRANSIENT,    5);
        add_quota(ckpt, ARM_TFIB_REF,  SUITE_REF_TWIDDLE_PERSISTENT,   5);
        add_quota(ckpt, ARM_TFIB_REF,  SUITE_SIMULTANEOUS_COMMON_MODE, 5);
        add_quota(ckpt, ARM_TFIB_REF,  SUITE_CHECKER_LOGIC_TRANSIENT,  3);
        add_quota(ckpt, ARM_TFIB_REF,  SUITE_CHECKER_LOGIC_PERSISTENT, 3);
        add_quota(ckpt, ARM_TFIB_REF,  SUITE_SHAM_CONTROL,             2);
        add_quota(ckpt, ARM_TFIB_REF,  SUITE_POSITIVE_SDC_CONTROL,     2);

        add_quota(ckpt, ARM_TFIB_META, SUITE_CLEAN_CONTROL,            4);
        add_quota(ckpt, ARM_TFIB_META, SUITE_OP_TWIDDLE_TRANSIENT,     4);
        add_quota(ckpt, ARM_TFIB_META, SUITE_OP_TWIDDLE_PERSISTENT,    4);
        add_quota(ckpt, ARM_TFIB_META, SUITE_META_TAG_TRANSIENT,       4);
        add_quota(ckpt, ARM_TFIB_META, SUITE_META_TAG_PERSISTENT,      4);
        add_quota(ckpt, ARM_TFIB_META, SUITE_CHECKER_LOGIC_TRANSIENT,  2);
        add_quota(ckpt, ARM_TFIB_META, SUITE_CHECKER_LOGIC_PERSISTENT, 2);
        add_quota(ckpt, ARM_TFIB_META, SUITE_SHAM_CONTROL,             2);
        add_quota(ckpt, ARM_TFIB_META, SUITE_POSITIVE_SDC_CONTROL,     2);
    } else {
        /* Exact 3,300-trial full campaign (2,400 active fault + 900 controls) */
        add_quota(ckpt, ARM_CLEAN,     SUITE_CLEAN_CONTROL,            150);

        add_quota(ckpt, ARM_BASELINE,  SUITE_CLEAN_CONTROL,            150);
        add_quota(ckpt, ARM_BASELINE,  SUITE_OP_TWIDDLE_TRANSIENT,     150);
        add_quota(ckpt, ARM_BASELINE,  SUITE_OP_TWIDDLE_PERSISTENT,    150);
        add_quota(ckpt, ARM_BASELINE,  SUITE_SIMULTANEOUS_COMMON_MODE, 150);
        add_quota(ckpt, ARM_BASELINE,  SUITE_CHECKER_LOGIC_TRANSIENT,  100);
        add_quota(ckpt, ARM_BASELINE,  SUITE_CHECKER_LOGIC_PERSISTENT, 100);
        add_quota(ckpt, ARM_BASELINE,  SUITE_SHAM_CONTROL,              50);
        add_quota(ckpt, ARM_BASELINE,  SUITE_POSITIVE_SDC_CONTROL,      50);

        add_quota(ckpt, ARM_TFIB_REF,  SUITE_CLEAN_CONTROL,            150);
        add_quota(ckpt, ARM_TFIB_REF,  SUITE_OP_TWIDDLE_TRANSIENT,     150);
        add_quota(ckpt, ARM_TFIB_REF,  SUITE_OP_TWIDDLE_PERSISTENT,    150);
        add_quota(ckpt, ARM_TFIB_REF,  SUITE_REF_TWIDDLE_TRANSIENT,    150);
        add_quota(ckpt, ARM_TFIB_REF,  SUITE_REF_TWIDDLE_PERSISTENT,   150);
        add_quota(ckpt, ARM_TFIB_REF,  SUITE_SIMULTANEOUS_COMMON_MODE, 150);
        add_quota(ckpt, ARM_TFIB_REF,  SUITE_CHECKER_LOGIC_TRANSIENT,  100);
        add_quota(ckpt, ARM_TFIB_REF,  SUITE_CHECKER_LOGIC_PERSISTENT, 100);
        add_quota(ckpt, ARM_TFIB_REF,  SUITE_SHAM_CONTROL,              50);
        add_quota(ckpt, ARM_TFIB_REF,  SUITE_POSITIVE_SDC_CONTROL,      50);

        add_quota(ckpt, ARM_TFIB_META, SUITE_CLEAN_CONTROL,            150);
        add_quota(ckpt, ARM_TFIB_META, SUITE_OP_TWIDDLE_TRANSIENT,     150);
        add_quota(ckpt, ARM_TFIB_META, SUITE_OP_TWIDDLE_PERSISTENT,    150);
        add_quota(ckpt, ARM_TFIB_META, SUITE_META_TAG_TRANSIENT,       150);
        add_quota(ckpt, ARM_TFIB_META, SUITE_META_TAG_PERSISTENT,      150);
        add_quota(ckpt, ARM_TFIB_META, SUITE_CHECKER_LOGIC_TRANSIENT,  100);
        add_quota(ckpt, ARM_TFIB_META, SUITE_CHECKER_LOGIC_PERSISTENT, 100);
        add_quota(ckpt, ARM_TFIB_META, SUITE_SHAM_CONTROL,              50);
        add_quota(ckpt, ARM_TFIB_META, SUITE_POSITIVE_SDC_CONTROL,      50);
    }

    /* Fisher-Yates shuffle using CSPRNG rejection sampling to eliminate order bias */
    for (uint32_t i = ckpt->total_trials - 1; i > 0; i--) {
        uint32_t j = csprng_random_bounded(i + 1);
        trial_spec_t tmp = ckpt->schedule[i];
        ckpt->schedule[i] = ckpt->schedule[j];
        ckpt->schedule[j] = tmp;
    }
}

/* =========================================================================
 * Helper Utilities (Hex parsing, Fingerprinting, Bitmaps, Checkpointing)
 * ========================================================================= */

static int parse_hex_seed(const char *hex, uint8_t out[CSPRNG_SEED_BYTES]) {
    if (!hex || strlen(hex) != CSPRNG_SEED_BYTES * 2) return -1;
    for (size_t i = 0; i < CSPRNG_SEED_BYTES; i++) {
        unsigned int byte_val = 0;
        if (sscanf(hex + (i * 2), "%2x", &byte_val) != 1) return -1;
        out[i] = (uint8_t)byte_val;
    }
    return 0;
}

static uint64_t fnv1a_64(const uint8_t *data, size_t len) {
    uint64_t h = 14695981039346656037ULL;
    for (size_t i = 0; i < len; i++) {
        h ^= (uint64_t)data[i];
        h *= 1099511628211ULL;
    }
    return h;
}

static bool bitmap_test(const uint8_t *bm, uint32_t idx) {
    return (bm[idx >> 3] & (uint8_t)(1u << (idx & 7u))) != 0;
}

static void bitmap_set(uint8_t *bm, uint32_t idx) {
    bm[idx >> 3] |= (uint8_t)(1u << (idx & 7u));
}

static void save_checkpoint(const char *path, const campaign_checkpoint_t *ckpt) {
    FILE *fp = fopen(path, "wb");
    if (!fp) {
        fprintf(stderr, "FATAL: Unable to write checkpoint %s\n", path);
        exit(1);
    }
    if (fwrite(ckpt, sizeof(*ckpt), 1, fp) != 1) {
        fprintf(stderr, "FATAL: Short write on checkpoint %s\n", path);
        fclose(fp);
        exit(1);
    }
    fclose(fp);
}

static void load_checkpoint(const char *path, campaign_checkpoint_t *ckpt) {
    FILE *fp = fopen(path, "rb");
    if (!fp) {
        fprintf(stderr, "FATAL: Unable to open checkpoint %s\n", path);
        exit(1);
    }
    if (fread(ckpt, sizeof(*ckpt), 1, fp) != 1) {
        fprintf(stderr, "FATAL: Corrupt or truncated checkpoint %s\n", path);
        fclose(fp);
        exit(1);
    }
    fclose(fp);
    if (ckpt->magic != CHECKPOINT_MAGIC || ckpt->total_trials == 0 || ckpt->total_trials > MAX_CAMPAIGN_TRIALS) {
        fprintf(stderr, "FATAL: Invalid checkpoint header\n");
        exit(1);
    }
}

static uint32_t verify_existing_csv_and_check_dups(const char *csv_path, campaign_checkpoint_t *ckpt) {
    FILE *fp = fopen(csv_path, "r");
    if (!fp) {
        fprintf(stderr, "FATAL: Resume CSV %s not found\n", csv_path);
        exit(1);
    }
    char line[1024];
    uint32_t row_count = 0;
    uint8_t csv_seen[MAX_CAMPAIGN_TRIALS / 8];
    memset(csv_seen, 0, sizeof(csv_seen));

    if (!fgets(line, sizeof(line), fp)) {
        fprintf(stderr, "FATAL: Resume CSV %s has no header\n", csv_path);
        fclose(fp);
        exit(1);
    }

    while (fgets(line, sizeof(line), fp)) {
        if (line[0] == '\n' || line[0] == '\r' || line[0] == '\0') continue;
        char *comma1 = strchr(line, ',');
        if (!comma1) {
            fprintf(stderr, "FATAL: Malformed CSV row during resume\n");
            fclose(fp);
            exit(1);
        }
        unsigned long tid = strtoul(comma1 + 1, NULL, 10);
        if (tid >= ckpt->total_trials) {
            fprintf(stderr, "FATAL: Out-of-range trial_id %lu in CSV\n", tid);
            fclose(fp);
            exit(1);
        }
        if (bitmap_test(csv_seen, (uint32_t)tid)) {
            fprintf(stderr, "FATAL: Duplicate trial_id %lu detected in CSV!\n", tid);
            fclose(fp);
            exit(1);
        }
        bitmap_set(csv_seen, (uint32_t)tid);
        row_count++;
    }
    fclose(fp);

    if (row_count != ckpt->completed_trials) {
        fprintf(stderr, "FATAL: CSV row count (%u) != checkpoint completed_trials (%u)\n",
                row_count, ckpt->completed_trials);
        exit(1);
    }
    for (uint32_t i = 0; i < row_count; i++) {
        if (!bitmap_test(csv_seen, i) || !bitmap_test(ckpt->seen_bitmap, i)) {
            fprintf(stderr, "FATAL: Missing trial_id %u during resume verification!\n", i);
            exit(1);
        }
    }
    return row_count;
}

/* =========================================================================
 * Main Campaign Loop & Validation
 * ========================================================================= */

static void compute_canonical_rejection(uint8_t ss_rej[SS_BYTES], const uint8_t sk[SK_BYTES], const uint8_t ct[CT_BYTES]) {
    uint8_t buf[SS_BYTES + CT_BYTES];
    memcpy(buf, sk + (SK_BYTES - SS_BYTES), SS_BYTES);
    memcpy(buf + SS_BYTES, ct, CT_BYTES);
    fips202_ref_shake256(ss_rej, SS_BYTES, buf, sizeof(buf));
}

int main(int argc, char **argv) {
    bool is_pilot = false;
    bool is_full = false;
    bool is_resume = false;
    bool use_deterministic = false;
    uint32_t stop_after = 0;
    const char *output_override = NULL;
    const char *checkpoint_path = "research_phase3_randomized/campaign_checkpoint.dat";
    const char *resume_path = NULL;
    const char *det_seed_hex = NULL;
    const char *campaign_id_arg = NULL;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--pilot") == 0) {
            is_pilot = true;
        } else if (strcmp(argv[i], "--full") == 0) {
            is_full = true;
        } else if (strcmp(argv[i], "--output") == 0 && i + 1 < argc) {
            output_override = argv[++i];
        } else if (strcmp(argv[i], "--checkpoint") == 0 && i + 1 < argc) {
            checkpoint_path = argv[++i];
        } else if (strcmp(argv[i], "--resume") == 0 && i + 1 < argc) {
            is_resume = true;
            resume_path = argv[++i];
        } else if (strcmp(argv[i], "--stop-after") == 0 && i + 1 < argc) {
            stop_after = (uint32_t)strtoul(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "--deterministic") == 0 && i + 1 < argc) {
            use_deterministic = true;
            det_seed_hex = argv[++i];
        } else if (strcmp(argv[i], "--campaign-id") == 0 && i + 1 < argc) {
            campaign_id_arg = argv[++i];
        } else {
            fprintf(stderr, "Unknown or incomplete option: %s\n", argv[i]);
            return 1;
        }
    }

    if (!is_resume && !is_pilot && !is_full) {
        fprintf(stderr, "Usage: randomized_campaign_runner (--pilot | --full | --resume <ckpt>) [options]\n");
        return 1;
    }

    campaign_checkpoint_t ckpt;
    memset(&ckpt, 0, sizeof(ckpt));
    FILE *csv_fp = NULL;

    if (is_resume) {
        load_checkpoint(resume_path, &ckpt);
        checkpoint_path = resume_path;
        verify_existing_csv_and_check_dups(ckpt.output_csv, &ckpt);

        if (ckpt.rng_mode == CSPRNG_MODE_DETERMINISTIC_TEST) {
            if (csprng_init_deterministic(ckpt.det_seed, ckpt.det_stream_id) != CSPRNG_SUCCESS) {
                fprintf(stderr, "FATAL: Deterministic RNG re-init failed on resume\n");
                return 1;
            }
            /* Fast-forward exact SHAKE-256 stream bytes consumed before checkpoint */
            uint8_t discard[256];
            uint64_t remaining = ckpt.rng_bytes_consumed;
            while (remaining > 0) {
                size_t chunk = (remaining > sizeof(discard)) ? sizeof(discard) : (size_t)remaining;
                if (csprng_get_bytes(discard, chunk) != CSPRNG_SUCCESS) {
                    fprintf(stderr, "FATAL: Fast-forward failed on resume\n");
                    return 1;
                }
                remaining -= chunk;
            }
        } else {
            if (csprng_init_production() != CSPRNG_SUCCESS) {
                fprintf(stderr, "FATAL: OS CSPRNG init failed on resume\n");
                return 1;
            }
        }

        csv_fp = fopen(ckpt.output_csv, "a");
        if (!csv_fp) {
            perror("Failed to reopen CSV in append mode");
            return 1;
        }
        printf("Resuming campaign '%s' from trial %u / %u -> %s\n",
               ckpt.campaign_id, ckpt.completed_trials, ckpt.total_trials, ckpt.output_csv);
    } else {
        ckpt.magic = CHECKPOINT_MAGIC;
        if (use_deterministic) {
            if (parse_hex_seed(det_seed_hex, ckpt.det_seed) != 0) {
                fprintf(stderr, "FATAL: --deterministic requires exact 64 hex characters (32 bytes)\n");
                return 1;
            }
            ckpt.rng_mode = CSPRNG_MODE_DETERMINISTIC_TEST;
            ckpt.det_stream_id = 1ULL;
            if (csprng_init_deterministic(ckpt.det_seed, ckpt.det_stream_id) != CSPRNG_SUCCESS) {
                fprintf(stderr, "FATAL: Deterministic RNG initialization failed\n");
                return 1;
            }
        } else {
            ckpt.rng_mode = CSPRNG_MODE_PRODUCTION_OS;
            if (csprng_init_production() != CSPRNG_SUCCESS) {
                fprintf(stderr, "FATAL: Production OS CSPRNG initialization failed\n");
                return 1;
            }
        }

        const char *default_out = is_pilot
            ? "research_phase3_randomized/pilot_trial_results.csv"
            : "research_phase3_randomized/randomized_trial_results.csv";
        snprintf(ckpt.output_csv, sizeof(ckpt.output_csv), "%s", output_override ? output_override : default_out);

        if (campaign_id_arg) {
            snprintf(ckpt.campaign_id, sizeof(ckpt.campaign_id), "%s", campaign_id_arg);
        } else {
            snprintf(ckpt.campaign_id, sizeof(ckpt.campaign_id), "%s",
                     is_pilot ? "ASTRA_PHASE3_PILOT_100" : "ASTRA_PHASE3_FULL_3300");
        }

        build_schedule(&ckpt, is_pilot);
        save_checkpoint(checkpoint_path, &ckpt);

        csv_fp = fopen(ckpt.output_csv, "w");
        if (!csv_fp) {
            perror("Failed to create output CSV");
            return 1;
        }
        fprintf(csv_fp,
                "campaign_id,trial_id,rng_mode,rng_identifier,configuration,fault_suite,fault_type,"
                "ntt_direction,stage,butterfly_index,bit_position,persistence,"
                "fault_activated,monitor_detected,recovery_attempted,recovered_success,"
                "output_correct,implicit_rejection,silent_data_corruption,final_status,outcome_class,execution_time_ns\n");
        fflush(csv_fp);
    }

    char rng_ident[CSPRNG_REPRO_ID_MAX_LEN];
    csprng_get_reproducibility_id(rng_ident, sizeof(rng_ident));
    const char *rng_mode_str = (csprng_get_mode() == CSPRNG_MODE_PRODUCTION_OS)
        ? "PRODUCTION_OS_CSPRNG" : "DETERMINISTIC_TEST_MODE";

    printf("================================================================================\n");
    printf("ASTRA-Sec Phase 3 Randomized Campaign: %s\n", ckpt.campaign_id);
    printf("Mode: %s | Entropy: %s\n", rng_mode_str, csprng_get_entropy_source());
    printf("Repro ID: %s\n", rng_ident);
    printf("Trials: %u (Starting at %u) | Output: %s\n",
           ckpt.total_trials, ckpt.completed_trials, ckpt.output_csv);
    printf("================================================================================\n");

    uint8_t pk[PK_BYTES], sk[SK_BYTES], ct[CT_BYTES];
    uint8_t ss_expected[SS_BYTES], ss_oracle_dec[SS_BYTES], ss_rej_expected[SS_BYTES], ss_out[SS_BYTES];
    uint8_t seed_buf[64 + 32];

    uint32_t sdc_unexpected = 0;
    uint32_t sham_anomalies = 0;
    uint32_t clean_false_alarms = 0;
    uint32_t pos_sdc_misses = 0;
    uint32_t inconclusive_count = 0;
    uint32_t executed_this_run = 0;

    for (uint32_t tid = ckpt.completed_trials; tid < ckpt.total_trials; tid++) {
        if (stop_after > 0 && executed_this_run >= stop_after) {
            ckpt.rng_bytes_consumed = csprng_get_bytes_generated();
            save_checkpoint(checkpoint_path, &ckpt);
            fflush(csv_fp);
            fclose(csv_fp);
            csprng_close();
            printf("Stopped cleanly after %u new trials (checkpoint saved at %u / %u).\n",
                   executed_this_run, ckpt.completed_trials, ckpt.total_trials);
            return 0;
        }

        if (bitmap_test(ckpt.seen_bitmap, tid)) {
            fprintf(stderr, "FATAL: Duplicate trial_id %u prevented!\n", tid);
            fclose(csv_fp);
            return 1;
        }

        /* 1. Sample cryptographically secure random keypair + ciphertext seeds */
        if (csprng_get_bytes(seed_buf, sizeof(seed_buf)) != CSPRNG_SUCCESS) {
            fprintf(stderr, "FATAL: CSPRNG failure generating trial cryptographic seeds!\n");
            fclose(csv_fp);
            return 1;
        }

        uint64_t fp_hash = fnv1a_64(seed_buf, sizeof(seed_buf));
        for (uint32_t prev = 0; prev < tid; prev++) {
            if (ckpt.seed_fingerprints[prev] == fp_hash) {
                fprintf(stderr, "FATAL: Duplicate cryptographic seed fingerprint at trial %u!\n", tid);
                fclose(csv_fp);
                return 1;
            }
        }
        ckpt.seed_fingerprints[tid] = fp_hash;

        if (mlkem768_clean_keypair_derand(pk, sk, seed_buf) != 0) {
            fprintf(stderr, "FATAL: Oracle KeyGen failed at trial %u\n", tid);
            fclose(csv_fp);
            return 1;
        }
        if (mlkem768_clean_enc_derand(ct, ss_expected, pk, seed_buf + 64) != 0) {
            fprintf(stderr, "FATAL: Oracle Encaps failed at trial %u\n", tid);
            fclose(csv_fp);
            return 1;
        }
        if (mlkem768_clean_dec(ss_oracle_dec, ct, sk) != 0 ||
            memcmp(ss_oracle_dec, ss_expected, SS_BYTES) != 0) {
            fprintf(stderr, "FATAL: Clean oracle roundtrip verification failed at trial %u\n", tid);
            fclose(csv_fp);
            return 1;
        }
        compute_canonical_rejection(ss_rej_expected, sk, ct);

        /* 2. Sample fault locus parameters using unbiased rejection sampling */
        uint32_t dir_val   = csprng_uniform_range(0, 1);
        uint32_t stage_val = csprng_uniform_range(1, 7);
        uint32_t b_idx_val = csprng_uniform_range(0, 127);
        uint32_t bit_val   = csprng_uniform_range(0, 15);

        arm_config_t arm = (arm_config_t)ckpt.schedule[tid].arm;
        fault_suite_id_t suite = (fault_suite_id_t)ckpt.schedule[tid].suite;
        bool persistent = suite_is_persistent(suite);
        tfib_fault_locus_t locus = suite_to_locus(suite);

        phase3_fault_reset();
        tfib_reset_all_stats();

        if (arm == ARM_TFIB_REF) {
            tfib_set_mode(TFIB_MODE_REF);
        } else if (arm == ARM_TFIB_META) {
            tfib_set_mode(TFIB_MODE_META);
        } else {
            tfib_set_mode(TFIB_MODE_BASELINE);
        }

        if (arm != ARM_CLEAN && suite != SUITE_CLEAN_CONTROL && suite != SUITE_POSITIVE_SDC_CONTROL) {
            phase3_fault_arm(
                locus,
                (dir_val == 0) ? PHASE3_DIR_FORWARD : PHASE3_DIR_INVERSE,
                (unsigned)stage_val,
                (unsigned)b_idx_val,
                (uint8_t)bit_val,
                persistent,
                (suite == SUITE_SHAM_CONTROL)
            );
        }

        /* 3. Execute timed decapsulation under test */
        uint32_t status = 0;
        memset(ss_out, 0, sizeof(ss_out));
        uint64_t t0 = get_monotonic_ns();
        if (arm == ARM_CLEAN) {
            int rc = mlkem768_clean_dec(ss_out, ct, sk);
            status = (rc == 0) ? 0x5A5A5A5AU : 0xFFFFFFFFU;
        } else {
            int rc = mlkem768_dec_monitored(ss_out, ct, sk, &status);
            (void)rc;
        }
        uint64_t t1 = get_monotonic_ns();
        uint64_t elapsed_ns = (t1 >= t0) ? (t1 - t0) : 0;

        /* Positive SDC control deliberately corrupts returned shared secret post-decaps */
        if (suite == SUITE_POSITIVE_SDC_CONTROL) {
            ss_out[0] ^= 0xFFu;
        }

        /* 4. Evaluate outcomes against independent oracle */
        bool fault_act = (arm != ARM_CLEAN) && (g_tfib_fault.trigger_count > 0);
        if (suite == SUITE_POSITIVE_SDC_CONTROL) {
            fault_act = true;
        }
        bool mon_det   = (arm != ARM_CLEAN) && (tfib_get_total_mismatches() > 0);
        bool rec_att   = mon_det;
        bool rec_succ  = (arm != ARM_CLEAN) && (tfib_get_total_recoveries() > 0);
        bool ss_match  = (memcmp(ss_out, ss_expected, SS_BYTES) == 0);
        bool rej_match = (memcmp(ss_out, ss_rej_expected, SS_BYTES) == 0);
        bool sdc       = (!ss_match && !rej_match);

        const char *outcome = "INCONCLUSIVE";
        if (suite == SUITE_POSITIVE_SDC_CONTROL) {
            if (sdc) {
                outcome = "HARNESS_SDC_DETECTED";
            } else {
                outcome = "HARNESS_SDC_MISSED";
                pos_sdc_misses++;
            }
        } else if (suite == SUITE_CLEAN_CONTROL || suite == SUITE_SHAM_CONTROL) {
            bool sham_ok = (suite != SUITE_SHAM_CONTROL) || (phase3_get_sham_invocations() > 0);
            if (sham_ok && !fault_act && !mon_det && ss_match && status == 0x5A5A5A5AU) {
                outcome = "CLEAN_SUCCESS";
            } else {
                outcome = sdc ? "SILENT_DATA_CORRUPTION" : "FALSE_ALARM_OR_ANOMALY";
                if (suite == SUITE_SHAM_CONTROL) sham_anomalies++;
                else clean_false_alarms++;
            }
        } else {
            if (sdc) {
                outcome = "SILENT_DATA_CORRUPTION";
                sdc_unexpected++;
            } else if (ss_match && status == 0x5A5A5A5AU && rec_succ) {
                outcome = "GENUINE_RECOVERY";
            } else if (!mon_det && fault_act && ss_match && status == 0x5A5A5A5AU) {
                outcome = "INEFFECTIVE_FAULT_VALID";
            } else if (rej_match && (status == 0xFFFFFFFFU || status == 0xA5A5A5A5U)) {
                outcome = mon_det ? "SAFE_FAIL_STOP" : "LOCAL_BLIND_FO_CONTAINED";
            } else {
                outcome = "INCONCLUSIVE";
                inconclusive_count++;
            }
        }

        if (suite == SUITE_CLEAN_CONTROL || suite == SUITE_POSITIVE_SDC_CONTROL || suite == SUITE_SHAM_CONTROL) {
            /* Keep stage/butterfly/bit columns deterministic or recorded as sampled;
               direction string reflects sampled parameter */
        }

        bitmap_set(ckpt.seen_bitmap, tid);
        ckpt.completed_trials = tid + 1;
        executed_this_run++;

        fprintf(csv_fp,
                "%s,%u,%s,%s,%s,%s,%s,%s,%u,%u,%u,%d,%d,%d,%d,%d,%d,%d,%d,0x%08X,%s,%" PRIu64 "\n",
                ckpt.campaign_id,
                tid,
                rng_mode_str,
                rng_ident,
                arm_name(arm),
                suite_name(suite),
                suite_fault_type(suite),
                (dir_val == 0) ? "FORWARD" : "INVERSE",
                (unsigned)stage_val,
                (unsigned)b_idx_val,
                (unsigned)bit_val,
                persistent ? 1 : 0,
                fault_act ? 1 : 0,
                mon_det ? 1 : 0,
                rec_att ? 1 : 0,
                rec_succ ? 1 : 0,
                ss_match ? 1 : 0,
                rej_match ? 1 : 0,
                sdc ? 1 : 0,
                status,
                outcome,
                (uint64_t)elapsed_ns);

        if ((tid + 1) % CHECKPOINT_INTERVAL == 0 || (tid + 1) == ckpt.total_trials) {
            fflush(csv_fp);
            ckpt.rng_bytes_consumed = csprng_get_bytes_generated();
            save_checkpoint(checkpoint_path, &ckpt);
        }
    }

    fclose(csv_fp);
    csprng_close();

    printf("\nCampaign Complete: %u / %u trials executed\n", ckpt.completed_trials, ckpt.total_trials);
    printf("  Unexpected SDC       : %u\n", sdc_unexpected);
    printf("  Clean False Alarms   : %u\n", clean_false_alarms);
    printf("  Sham Anomalies       : %u\n", sham_anomalies);
    printf("  Pos-SDC Misses       : %u\n", pos_sdc_misses);
    printf("  Inconclusive         : %u\n", inconclusive_count);

    if (sdc_unexpected > 0 || clean_false_alarms > 0 || sham_anomalies > 0 ||
        pos_sdc_misses > 0 || inconclusive_count > 0) {
        fprintf(stderr, "VALIDATION WARNING/FAILURE: Check anomaly counters above!\n");
        return 2;
    }

    printf("ALL PILOT/CAMPAIGN CORRECTNESS AND CLASSIFICATION CHECKS PASSED!\n");
    return 0;
}
