
#include "../src/pqc_engine.h"
#include <oqs/oqs.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
    OQS_KEM *kem = OQS_KEM_new(OQS_KEM_alg_ml_kem_768);

    if (!kem) {
        fprintf(stderr, "ERROR: ML-KEM-768 unavailable.\n");
        return 1;
    }

    uint8_t *public_key = malloc(kem->length_public_key);
    uint8_t *secret_key = malloc(kem->length_secret_key);
    uint8_t *kem_ciphertext = malloc(kem->length_ciphertext);
    uint8_t *sender_secret = malloc(kem->length_shared_secret);
    uint8_t *receiver_secret = malloc(kem->length_shared_secret);

    if (!public_key || !secret_key || !kem_ciphertext ||
        !sender_secret || !receiver_secret) {
        fprintf(stderr, "ERROR: Memory allocation failed.\n");
        goto cleanup;
    }

    printf("Step 1: Generating QuantumVault keypair...\n");

    if (qv_generate_keypair(
            "build/test_public.key",
            "build/test_secret.key") != 0) {
        fprintf(stderr, "ERROR: Keypair generation failed.\n");
        goto cleanup;
    }

    FILE *f = fopen("build/test_public.key", "rb");

    if (!f || fread(public_key, 1, kem->length_public_key, f)
              != kem->length_public_key) {
        if (f) fclose(f);
        fprintf(stderr, "ERROR: Public key read failed.\n");
        goto cleanup;
    }
    fclose(f);

    printf("Step 2: Generating sender shared secret...\n");

    if (OQS_KEM_encaps(
            kem, kem_ciphertext, sender_secret, public_key
        ) != OQS_SUCCESS) {
        fprintf(stderr, "ERROR: Encapsulation failed.\n");
        goto cleanup;
    }

    printf("Step 3: Calling QuantumVault decapsulation...\n");

    if (qv_decapsulate_shared_secret(
            kem_ciphertext,
            kem->length_ciphertext,
            "build/test_secret.key",
            receiver_secret,
            kem->length_shared_secret) != 0) {
        fprintf(stderr, "ERROR: QuantumVault decapsulation failed.\n");
        goto cleanup;
    }

    printf("Step 4: Comparing shared secrets...\n");

    if (memcmp(sender_secret, receiver_secret,
               kem->length_shared_secret) != 0) {
        fprintf(stderr, "FAILED: Shared secrets do not match.\n");
        goto cleanup;
    }

    printf("\nSUCCESS: Sender and receiver shared secrets match!\n");
    printf("QuantumVault ML-KEM-768 decapsulation verified.\n");

    free(public_key);
    OQS_MEM_secure_free(secret_key, kem->length_secret_key);
    free(kem_ciphertext);
    OQS_MEM_secure_free(sender_secret, kem->length_shared_secret);
    OQS_MEM_secure_free(receiver_secret, kem->length_shared_secret);
    OQS_KEM_free(kem);
    return 0;

cleanup:
    free(public_key);
    OQS_MEM_secure_free(secret_key, kem->length_secret_key);
    free(kem_ciphertext);
    OQS_MEM_secure_free(sender_secret, kem->length_shared_secret);
    OQS_MEM_secure_free(receiver_secret, kem->length_shared_secret);
    OQS_KEM_free(kem);
    return 1;
}


