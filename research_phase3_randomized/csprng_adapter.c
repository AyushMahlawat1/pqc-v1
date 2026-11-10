/**
 * csprng_adapter.c — Cryptographically Secure Random Number Generator Implementation
 *
 * Implements OS-backed CSPRNG (BCryptGenRandom on Windows, getrandom on POSIX)
 * and self-contained FIPS 202 SHAKE-256 for deterministic test reproducibility.
 *
 * Project: ASTRA-Sec / TFIB ML-KEM-768 Fault Resilience Research
 * Research Phase 3 — Task 3: CSPRNG-Seeded Randomized Fault-Injection Campaign
 * Date: 2026-11-10
 */

#define _POSIX_C_SOURCE 200809L
#include "csprng_adapter.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#if defined(_WIN32) || defined(_WIN64)
#define CSPRNG_PLATFORM_WINDOWS 1
#include <windows.h>
#include <bcrypt.h>
#else
#define CSPRNG_PLATFORM_POSIX 1
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#if defined(__linux__)
#include <sys/random.h>
#endif
#endif

/* =========================================================================
 * Internal Self-Contained FIPS 202 Keccak-f[1600] / SHAKE-256 Implementation
 * Guarantees zero external dependency for deterministic test reproducibility.
 * ========================================================================= */

#define KECCAK_ROUNDS 24
#define SHAKE256_RATE 136

static const uint64_t keccakf_rndc[KECCAK_ROUNDS] = {
    0x0000000000000001ULL, 0x0000000000008082ULL, 0x800000000000808aULL,
    0x8000000080008000ULL, 0x000000000000808bULL, 0x0000000080000001ULL,
    0x8000000080008081ULL, 0x8000000000008009ULL, 0x000000000000008aULL,
    0x0000000000000088ULL, 0x0000000080008009ULL, 0x000000008000000aULL,
    0x000000008000808bULL, 0x800000000000008bULL, 0x8000000000008089ULL,
    0x8000000000008003ULL, 0x8000000000008002ULL, 0x8000000000000080ULL,
    0x000000000000800aULL, 0x800000008000000aULL, 0x8000000080008081ULL,
    0x8000000000008080ULL, 0x0000000080000001ULL, 0x8000000080008008ULL
};

static const unsigned keccakf_rotc[24] = {
    1,  3,  6,  10, 15, 21, 28, 36, 45, 55, 2,  14,
    27, 41, 56, 8,  25, 43, 62, 18, 39, 61, 20, 44
};

static const unsigned keccakf_piln[24] = {
    10, 7,  11, 17, 18, 3, 5,  16, 8,  21, 24, 4,
    15, 23, 19, 13, 12, 2, 20, 14, 22, 9,  6,  1
};

static inline uint64_t rotl64(uint64_t x, unsigned c) {
    return (x << c) | (x >> (64 - c));
}

static void keccakf1600(uint64_t st[25]) {
    uint64_t bc[5], t;
    for (int round = 0; round < KECCAK_ROUNDS; round++) {
        /* Theta */
        for (int i = 0; i < 5; i++) {
            bc[i] = st[i] ^ st[i + 5] ^ st[i + 10] ^ st[i + 15] ^ st[i + 20];
        }
        for (int i = 0; i < 5; i++) {
            t = bc[(i + 4) % 5] ^ rotl64(bc[(i + 1) % 5], 1);
            for (int j = 0; j < 25; j += 5) {
                st[j + i] ^= t;
            }
        }
        /* Rho & Pi */
        t = st[1];
        for (int i = 0; i < 24; i++) {
            unsigned j = keccakf_piln[i];
            bc[0] = st[j];
            st[j] = rotl64(t, keccakf_rotc[i]);
            t = bc[0];
        }
        /* Chi */
        for (int j = 0; j < 25; j += 5) {
            for (int i = 0; i < 5; i++) {
                bc[i] = st[j + i];
            }
            for (int i = 0; i < 5; i++) {
                st[j + i] ^= (~bc[(i + 1) % 5]) & bc[(i + 2) % 5];
            }
        }
        /* Iota */
        st[0] ^= keccakf_rndc[round];
    }
}

typedef struct {
    uint64_t state[25];
    uint8_t buffer[SHAKE256_RATE];
    size_t buf_pos;
    bool finalized;
} shake256_ctx_t;

static void shake256_init(shake256_ctx_t *ctx) {
    memset(ctx, 0, sizeof(*ctx));
}

static void shake256_absorb(shake256_ctx_t *ctx, const uint8_t *in, size_t inlen) {
    while (inlen > 0) {
        size_t take = SHAKE256_RATE - ctx->buf_pos;
        if (take > inlen) take = inlen;
        for (size_t i = 0; i < take; i++) {
            ctx->buffer[ctx->buf_pos + i] = in[i];
        }
        ctx->buf_pos += take;
        in += take;
        inlen -= take;

        if (ctx->buf_pos == SHAKE256_RATE) {
            for (size_t i = 0; i < SHAKE256_RATE / 8; i++) {
                uint64_t word = 0;
                for (size_t b = 0; b < 8; b++) {
                    word |= ((uint64_t)ctx->buffer[i * 8 + b]) << (8 * b);
                }
                ctx->state[i] ^= word;
            }
            keccakf1600(ctx->state);
            ctx->buf_pos = 0;
        }
    }
}

static void shake256_finalize(shake256_ctx_t *ctx) {
    /* FIPS 202 SHAKE-256 domain separator: 0x1F */
    ctx->buffer[ctx->buf_pos] = 0x1F;
    for (size_t i = ctx->buf_pos + 1; i < SHAKE256_RATE; i++) {
        ctx->buffer[i] = 0x00;
    }
    ctx->buffer[SHAKE256_RATE - 1] |= 0x80;

    for (size_t i = 0; i < SHAKE256_RATE / 8; i++) {
        uint64_t word = 0;
        for (size_t b = 0; b < 8; b++) {
            word |= ((uint64_t)ctx->buffer[i * 8 + b]) << (8 * b);
        }
        ctx->state[i] ^= word;
    }
    keccakf1600(ctx->state);
    ctx->buf_pos = 0;
    ctx->finalized = true;
}

static void shake256_squeeze(shake256_ctx_t *ctx, uint8_t *out, size_t outlen) {
    if (!ctx->finalized) {
        shake256_finalize(ctx);
    }
    while (outlen > 0) {
        if (ctx->buf_pos == SHAKE256_RATE) {
            keccakf1600(ctx->state);
            ctx->buf_pos = 0;
        }
        size_t available = SHAKE256_RATE - ctx->buf_pos;
        size_t take = (available < outlen) ? available : outlen;

        for (size_t i = 0; i < take; i++) {
            size_t word_idx = (ctx->buf_pos + i) / 8;
            size_t byte_idx = (ctx->buf_pos + i) % 8;
            out[i] = (uint8_t)((ctx->state[word_idx] >> (8 * byte_idx)) & 0xFFu);
        }
        ctx->buf_pos += take;
        out += take;
        outlen -= take;
    }
}

/* =========================================================================
 * Adapter State Singleton
 * ========================================================================= */

typedef struct {
    csprng_mode_t mode;
    uint64_t bytes_generated;
    char repro_id[CSPRNG_REPRO_ID_MAX_LEN];
    char entropy_source[64];
    shake256_ctx_t deterministic_ctx;
} csprng_state_t;

static csprng_state_t g_csprng = {
    .mode = CSPRNG_MODE_UNINITIALIZED,
    .bytes_generated = 0
};

/* =========================================================================
 * Implementation: Lifecycle & Initialization
 * ========================================================================= */

int csprng_init_production(void) {
    memset(&g_csprng, 0, sizeof(g_csprng));

#if defined(CSPRNG_PLATFORM_WINDOWS)
    /* Test BCryptGenRandom availability */
    uint8_t test_buf[16];
    NTSTATUS status = BCryptGenRandom(NULL, test_buf, sizeof(test_buf), BCRYPT_USE_SYSTEM_PREFERRED_RNG);
    if (!BCRYPT_SUCCESS(status)) {
        return CSPRNG_ERR_OS_FAILURE;
    }

    g_csprng.mode = CSPRNG_MODE_PRODUCTION_OS;
    snprintf(g_csprng.entropy_source, sizeof(g_csprng.entropy_source), "Windows CNG BCryptGenRandom");

    /* Create unique session tag for reproducibility identifier */
    uint8_t session_tag[8];
    BCryptGenRandom(NULL, session_tag, sizeof(session_tag), BCRYPT_USE_SYSTEM_PREFERRED_RNG);
    snprintf(g_csprng.repro_id, sizeof(g_csprng.repro_id),
             "OS_BCRYPT_SYS_PREF:%02X%02X%02X%02X%02X%02X%02X%02X",
             session_tag[0], session_tag[1], session_tag[2], session_tag[3],
             session_tag[4], session_tag[5], session_tag[6], session_tag[7]);
    return CSPRNG_SUCCESS;

#elif defined(CSPRNG_PLATFORM_POSIX)
    uint8_t test_buf[16];
    int fd = open("/dev/urandom", O_RDONLY);
    if (fd < 0) {
        return CSPRNG_ERR_OS_FAILURE;
    }
    ssize_t rd = read(fd, test_buf, sizeof(test_buf));
    close(fd);
    if (rd != (ssize_t)sizeof(test_buf)) {
        return CSPRNG_ERR_OS_FAILURE;
    }

    g_csprng.mode = CSPRNG_MODE_PRODUCTION_OS;
    snprintf(g_csprng.entropy_source, sizeof(g_csprng.entropy_source), "POSIX /dev/urandom");
    snprintf(g_csprng.repro_id, sizeof(g_csprng.repro_id),
             "OS_POSIX_URANDOM:%02X%02X%02X%02X",
             test_buf[0], test_buf[1], test_buf[2], test_buf[3]);
    return CSPRNG_SUCCESS;

#else
    return CSPRNG_ERR_OS_FAILURE;
#endif
}

int csprng_init_deterministic(const uint8_t master_seed[CSPRNG_SEED_BYTES],
                              uint64_t stream_id) {
    if (!master_seed) return CSPRNG_ERR_NULL_POINTER;

    memset(&g_csprng, 0, sizeof(g_csprng));
    g_csprng.mode = CSPRNG_MODE_DETERMINISTIC_TEST;
    snprintf(g_csprng.entropy_source, sizeof(g_csprng.entropy_source), "FIPS 202 SHAKE-256 (Deterministic Test Mode)");

    shake256_init(&g_csprng.deterministic_ctx);
    shake256_absorb(&g_csprng.deterministic_ctx, master_seed, CSPRNG_SEED_BYTES);

    /* Absorb stream_id in fixed little-endian format */
    uint8_t stream_bytes[8];
    for (int i = 0; i < 8; i++) {
        stream_bytes[i] = (uint8_t)((stream_id >> (8 * i)) & 0xFFu);
    }
    shake256_absorb(&g_csprng.deterministic_ctx, stream_bytes, 8);
    shake256_finalize(&g_csprng.deterministic_ctx);

    snprintf(g_csprng.repro_id, sizeof(g_csprng.repro_id),
             "SHAKE256_SEED:%02X%02X%02X%02X..._STRM:%016llX",
             master_seed[0], master_seed[1], master_seed[2], master_seed[3],
             (unsigned long long)stream_id);

    return CSPRNG_SUCCESS;
}

void csprng_close(void) {
    memset(&g_csprng, 0, sizeof(g_csprng));
}

/* =========================================================================
 * Implementation: Generation Functions
 * ========================================================================= */

int csprng_get_bytes(uint8_t *out, size_t outlen) {
    if (!out) return CSPRNG_ERR_NULL_POINTER;
    if (outlen == 0) return CSPRNG_SUCCESS;

    if (g_csprng.mode == CSPRNG_MODE_PRODUCTION_OS) {
#if defined(CSPRNG_PLATFORM_WINDOWS)
        NTSTATUS status = BCryptGenRandom(NULL, out, (ULONG)outlen, BCRYPT_USE_SYSTEM_PREFERRED_RNG);
        if (!BCRYPT_SUCCESS(status)) {
            return CSPRNG_ERR_OS_FAILURE;
        }
        g_csprng.bytes_generated += outlen;
        return CSPRNG_SUCCESS;
#elif defined(CSPRNG_PLATFORM_POSIX)
        int fd = open("/dev/urandom", O_RDONLY);
        if (fd < 0) return CSPRNG_ERR_OS_FAILURE;
        size_t total = 0;
        while (total < outlen) {
            ssize_t rd = read(fd, out + total, outlen - total);
            if (rd <= 0) { close(fd); return CSPRNG_ERR_OS_FAILURE; }
            total += (size_t)rd;
        }
        close(fd);
        g_csprng.bytes_generated += outlen;
        return CSPRNG_SUCCESS;
#else
        return CSPRNG_ERR_OS_FAILURE;
#endif
    } else if (g_csprng.mode == CSPRNG_MODE_DETERMINISTIC_TEST) {
        shake256_squeeze(&g_csprng.deterministic_ctx, out, outlen);
        g_csprng.bytes_generated += outlen;
        return CSPRNG_SUCCESS;
    }

    return CSPRNG_ERR_UNINITIALIZED;
}

uint32_t csprng_random_u32(void) {
    uint8_t b[4];
    int rc = csprng_get_bytes(b, 4);
    if (rc != CSPRNG_SUCCESS) {
        fprintf(stderr, "FATAL: CSPRNG generation failure (code %d). Aborting.\n", rc);
        exit(1);
    }
    return (uint32_t)b[0] |
           ((uint32_t)b[1] << 8) |
           ((uint32_t)b[2] << 16) |
           ((uint32_t)b[3] << 24);
}

uint32_t csprng_random_bounded(uint32_t upper) {
    if (upper <= 1) return 0;

    /* Rejection Sampling: eliminates modulo bias completely.
     * Computes largest multiple of upper that fits in 2^32. */
    uint32_t threshold = (uint32_t)(0xFFFFFFFFu - (0xFFFFFFFFu % upper));
    uint32_t r;
    do {
        r = csprng_random_u32();
    } while (r >= threshold);

    return r % upper;
}

uint32_t csprng_uniform_range(uint32_t min_val, uint32_t max_val) {
    if (max_val <= min_val) return min_val;
    uint32_t span = max_val - min_val + 1;
    return min_val + csprng_random_bounded(span);
}

bool csprng_random_bool(void) {
    return (csprng_random_u32() & 1u) != 0;
}

uint32_t csprng_random_bits(uint8_t num_bits) {
    if (num_bits == 0) return 0;
    if (num_bits >= 32) return csprng_random_u32();
    uint32_t mask = (1u << num_bits) - 1u;
    return csprng_random_u32() & mask;
}

/* =========================================================================
 * Implementation: Diagnostics & Metadata
 * ========================================================================= */

csprng_mode_t csprng_get_mode(void) {
    return g_csprng.mode;
}

const char *csprng_get_entropy_source(void) {
    if (g_csprng.mode == CSPRNG_MODE_UNINITIALIZED) {
        return "UNINITIALIZED";
    }
    return g_csprng.entropy_source;
}

void csprng_get_reproducibility_id(char *out, size_t maxlen) {
    if (!out || maxlen == 0) return;
    if (g_csprng.mode == CSPRNG_MODE_UNINITIALIZED) {
        snprintf(out, maxlen, "UNINITIALIZED");
    } else {
        snprintf(out, maxlen, "%s", g_csprng.repro_id);
    }
}

uint64_t csprng_get_bytes_generated(void) {
    return g_csprng.bytes_generated;
}

