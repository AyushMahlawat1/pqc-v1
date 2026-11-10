#include <stdio.h>
#include <stdint.h>
#include <string.h>

int mlkem768_clean_keypair_derand(uint8_t *pk, uint8_t *sk, const uint8_t *coins);
int mlkem768_clean_enc_derand(uint8_t *ct, uint8_t *ss, const uint8_t *pk, const uint8_t *coins);
int mlkem768_clean_dec(uint8_t *ss, const uint8_t *ct, const uint8_t *sk);

int randombytes(uint8_t *out, size_t outlen) {
    memset(out, 0x42, outlen);
    return 0;
}

int main(void) {
    uint8_t pk[1184], sk[2400], ct[1088], ss1[32], ss2[32];
    uint8_t coins64[64], coins32[32];
    memset(coins64, 0x11, sizeof(coins64));
    memset(coins32, 0x22, sizeof(coins32));

    int rc1 = mlkem768_clean_keypair_derand(pk, sk, coins64);
    int rc2 = mlkem768_clean_enc_derand(ct, ss1, pk, coins32);
    int rc3 = mlkem768_clean_dec(ss2, ct, sk);

    printf("KeyGen: %d, Encaps: %d, Decaps: %d\n", rc1, rc2, rc3);
    printf("SS Match: %s\n", memcmp(ss1, ss2, 32) == 0 ? "YES" : "NO");
    return (rc1 == 0 && rc2 == 0 && rc3 == 0 && memcmp(ss1, ss2, 32) == 0) ? 0 : 1;
}

