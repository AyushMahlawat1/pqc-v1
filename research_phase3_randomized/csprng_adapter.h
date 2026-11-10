/**
 * csprng_adapter.h — Cryptographically Secure Random Number Generator Adapter
 *
 * Implements a dual-mode CSPRNG interface for randomized fault injection campaigns:
 *   1. Production Mode: OS kernel CSPRNG (Windows BCryptGenRandom / POSIX getrandom)
 *   2. Deterministic Test Mode: Cryptographic PRF/XOF based on FIPS 202 SHAKE-256
 *
 * Guarantees:
 *   - Zero silent fallback to rand() or timestamps
 *   - Exact rejection sampling to prevent modulo bias on non-power-of-two bounds
 *   - Error detection on entropy pool exhaustion or OS failure
 *   - Bounded memory footprint, zero heap allocations
 *   - Full transparency: records entropy source and reproducibility identifier
 *
 * Project: ASTRA-Sec / TFIB ML-KEM-768 Fault Resilience Research
 * Research Phase 3 — Task 3: CSPRNG-Seeded Randomized Fault-Injection Campaign
 * Date: 2026-11-10
 */

#ifndef CSPRNG_ADAPTER_H
#define CSPRNG_ADAPTER_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* =========================================================================
 * Enumerations & Return Codes
 * ========================================================================= */

typedef enum {
    CSPRNG_MODE_UNINITIALIZED = 0,
    CSPRNG_MODE_PRODUCTION_OS = 1,      /* OS Kernel CSPRNG (BCrypt / getrandom) */
    CSPRNG_MODE_DETERMINISTIC_TEST = 2  /* SHAKE-256 Deterministic PRF stream */
} csprng_mode_t;

#define CSPRNG_SUCCESS             0
#define CSPRNG_ERR_UNINITIALIZED  -1
#define CSPRNG_ERR_OS_FAILURE     -2
#define CSPRNG_ERR_NULL_POINTER   -3
#define CSPRNG_ERR_INVALID_PARAM  -4
#define CSPRNG_ERR_STREAM_EXHAUST -5

#define CSPRNG_SEED_BYTES         32
#define CSPRNG_REPRO_ID_MAX_LEN   96

/* =========================================================================
 * Public API: Lifecycle & Initialization
 * ========================================================================= */

/**
 * Initialize the CSPRNG in Production OS Mode.
 * On Windows: Uses BCryptGenRandom with BCRYPT_USE_SYSTEM_PREFERRED_RNG.
 * On POSIX:   Uses getrandom() syscall with fallback to /dev/urandom.
 *
 * @return CSPRNG_SUCCESS (0) on success, negative error code on failure.
 */
int csprng_init_production(void);

/**
 * Initialize the CSPRNG in Deterministic Test Mode.
 * Seeds a FIPS 202 SHAKE-256 XOF stream with the supplied 32-byte master seed
 * and a 64-bit stream/epoch identifier.
 *
 * IMPORTANT: This mode is strictly for reproducibility and test validation.
 * It is NOT an interactive OS CSPRNG.
 *
 * @param master_seed  32-byte deterministic master seed.
 * @param stream_id    Unique 64-bit stream/epoch discriminator.
 * @return CSPRNG_SUCCESS (0) on success, negative error code on failure.
 */
int csprng_init_deterministic(const uint8_t master_seed[CSPRNG_SEED_BYTES],
                              uint64_t stream_id);

/**
 * Close/reset the CSPRNG adapter and zeroize sensitive internal state.
 */
void csprng_close(void);

/* =========================================================================
 * Public API: Random Generation Functions
 * ========================================================================= */

/**
 * Fill a destination buffer with cryptographically secure random bytes.
 *
 * @param out     Destination buffer.
 * @param outlen  Number of bytes requested.
 * @return CSPRNG_SUCCESS on success, negative error code on failure.
 */
int csprng_get_bytes(uint8_t *out, size_t outlen);

/**
 * Generate a uniform random 32-bit unsigned integer in [0, 2^32 - 1].
 */
uint32_t csprng_random_u32(void);

/**
 * Generate a uniform random integer in [0, upper) using Rejection Sampling.
 * Eliminates modulo bias completely for any upper bound.
 *
 * @param upper  Strict upper bound (> 0).
 * @return Uniform random integer in [0, upper - 1].
 */
uint32_t csprng_random_bounded(uint32_t upper);

/**
 * Generate a uniform random integer in inclusive range [min_val, max_val].
 * Uses rejection sampling internally.
 *
 * @param min_val  Inclusive lower bound.
 * @param max_val  Inclusive upper bound (must be >= min_val).
 * @return Uniform random integer in [min_val, max_val].
 */
uint32_t csprng_uniform_range(uint32_t min_val, uint32_t max_val);

/**
 * Generate a uniform random boolean (50% true, 50% false).
 */
bool csprng_random_bool(void);

/**
 * Generate a random bitmask with `num_bits` random bits (0 <= num_bits <= 32).
 */
uint32_t csprng_random_bits(uint8_t num_bits);

/* =========================================================================
 * Public API: Diagnostics & Provenance Inspection
 * ========================================================================= */

/**
 * Get the currently active CSPRNG mode.
 */
csprng_mode_t csprng_get_mode(void);

/**
 * Get human-readable description of the active entropy source.
 */
const char *csprng_get_entropy_source(void);

/**
 * Get the campaign reproducibility identifier string.
 * In production mode: e.g. "OS_BCRYPT_SYSTEM_PREFERRED:<session_id>"
 * In deterministic mode: e.g. "SHAKE256_DETERMINISTIC_SEED:<hex_digest>"
 */
void csprng_get_reproducibility_id(char *out, size_t maxlen);

/**
 * Get the total number of random bytes generated since initialization.
 */
uint64_t csprng_get_bytes_generated(void);

#ifdef __cplusplus
}
#endif

#endif /* CSPRNG_ADAPTER_H */

