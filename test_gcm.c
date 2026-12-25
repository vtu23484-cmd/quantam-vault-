#include "pqc_engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x, msg) do { \
    if (!(x)) { printf("FAIL: %s\n", msg); return 1; } \
} while (0)

int main(void) {
    const char *pub = "build/gcm_public.key";
    const char *sec = "build/gcm_secret.key";

    const uint8_t message[] =
        "QuantumVault Day 3 AES-256-GCM authenticated encryption test.";

    size_t message_len = sizeof(message) - 1;
    uint8_t *container = NULL;
    size_t container_len = 0;
    uint8_t *decrypted = NULL;
    size_t decrypted_len = 0;

    printf("1. Generating ML-KEM-768 keys...\n");
    CHECK(qv_generate_keypair(pub, sec) == 0, "Key generation");
    printf("PASS\n");

    printf("2. Encrypting plaintext...\n");
    CHECK(qv_encrypt_buffer(message, message_len, pub,
                            &container, &container_len) == 0,
          "Encryption");
    CHECK(container != NULL, "Container allocation");
    printf("PASS: Container size = %zu bytes\n", container_len);

    printf("3. Decrypting and verifying plaintext...\n");
    CHECK(qv_decrypt_buffer(container, container_len, sec,
                            &decrypted, &decrypted_len) == 0,
          "Decryption");
    CHECK(decrypted_len == message_len, "Plaintext length");
    CHECK(memcmp(decrypted, message, message_len) == 0,
          "Plaintext content");
    qv_free_buffer(decrypted);
    decrypted = NULL;
    printf("PASS: Round-trip successful\n");

    printf("4. Testing ciphertext tampering...\n");
    size_t ciphertext_offset =
        QV_HEADER_SIZE + QV_MLKEM768_CIPHERTEXT_SIZE +
        QV_HKDF_SALT_SIZE + QV_GCM_NONCE_SIZE;

    CHECK(ciphertext_offset < container_len - QV_GCM_TAG_SIZE,
          "Ciphertext section bounds");

    container[ciphertext_offset] ^= 0x01;

    decrypted = NULL;
    decrypted_len = 0;

    CHECK(qv_decrypt_buffer(container, container_len, sec,
                            &decrypted, &decrypted_len) != 0,
          "Tampered ciphertext was accepted");
    CHECK(decrypted == NULL, "Plaintext released after tampering");
    CHECK(decrypted_len == 0, "Plaintext length not reset");
    printf("PASS: Tampered ciphertext rejected\n");

    container[ciphertext_offset] ^= 0x01;

    printf("5. Testing authentication-tag tampering...\n");
    container[container_len - 1] ^= 0x01;

    decrypted = NULL;
    decrypted_len = 0;

    CHECK(qv_decrypt_buffer(container, container_len, sec,
                            &decrypted, &decrypted_len) != 0,
          "Tampered tag was accepted");
    CHECK(decrypted == NULL, "Plaintext released after tag failure");
    CHECK(decrypted_len == 0, "Plaintext length not reset");
    printf("PASS: Tampered authentication tag rejected\n");

    qv_free_buffer(container);

    printf("\nALL AES-256-GCM TESTS PASSED!\n");
    return 0;
}
