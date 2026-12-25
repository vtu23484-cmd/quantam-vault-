#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <oqs/oqs.h>

int main(void) {
    OQS_SIG *sig = OQS_SIG_new("ML-DSA-65");
    if (sig == NULL) {
        sig = OQS_SIG_new("Dilithium3");
    }
    if (sig == NULL) {
        fprintf(stderr, "[ERROR] Neither ML-DSA-65 nor Dilithium3 is enabled in liboqs.\n");
        return EXIT_FAILURE;
    }

    printf("[+] Initialized Post-Quantum Signature Algorithm: %s\n", sig->method_name);

    uint8_t *public_key = malloc(sig->length_public_key);
    uint8_t *secret_key = malloc(sig->length_secret_key);
    uint8_t *signature  = malloc(sig->length_signature);
    size_t signature_len = 0;

    if (!public_key || !secret_key || !signature) {
        fprintf(stderr, "[ERROR] Memory allocation failed.\n");
        OQS_SIG_free(sig);
        return EXIT_FAILURE;
    }

    // 1. Generate Dilithium / ML-DSA keypair
    if (OQS_SIG_keypair(sig, public_key, secret_key) != OQS_SUCCESS) {
        fprintf(stderr, "[ERROR] Keypair generation failed.\n");
        return EXIT_FAILURE;
    }
    printf("[+] Generated keypair (PK: %zu B, SK: %zu B)\n",
           sig->length_public_key, sig->length_secret_key);

    // 2. Sign a sample vault payload
    uint8_t message[] = "QuantumVault Week 3 - Classified Blueprint Payload";
    size_t message_len = strlen((char *)message);

    if (OQS_SIG_sign(sig, signature, &signature_len, message, message_len, secret_key) != OQS_SUCCESS) {
        fprintf(stderr, "[ERROR] Signing failed.\n");
        return EXIT_FAILURE;
    }
    printf("[+] Signed payload (Signature length: %zu B)\n", signature_len);

    // 3. Verify authentic payload
    if (OQS_SIG_verify(sig, message, message_len, signature, signature_len, public_key) == OQS_SUCCESS) {
        printf("[PASS] Authentic payload signature verified.\n");
    } else {
        fprintf(stderr, "[FAIL] Authentic signature verification failed!\n");
        return EXIT_FAILURE;
    }

    // 4. Simulate 1-byte disk tampering and re-verify
    message[0] ^= 0xFF;
    if (OQS_SIG_verify(sig, message, message_len, signature, signature_len, public_key) != OQS_SUCCESS) {
        printf("[PASS] Tampered payload rejected by %s verification.\n", sig->method_name);
    } else {
        fprintf(stderr, "[FAIL] Tampered payload was incorrectly accepted!\n");
        return EXIT_FAILURE;
    }

    // Clean up securely
    OQS_MEM_secure_free(secret_key, sig->length_secret_key);
    free(public_key);
    free(signature);
    OQS_SIG_free(sig);
    return EXIT_SUCCESS;
}
