
#include "pqc_engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define EXPECTED_KEM_LENGTH 1088

static uint32_t read_u32_be(const uint8_t *buffer) {
    return ((uint32_t)buffer[0] << 24) |
           ((uint32_t)buffer[1] << 16) |
           ((uint32_t)buffer[2] << 8) |
           (uint32_t)buffer[3];
}

static uint64_t read_u64_be(const uint8_t *buffer) {
    uint64_t value = 0;

    for (int i = 0; i < 8; i++) {
        value = (value << 8) | buffer[i];
    }

    return value;
}

int main(void) {

    const char *public_key = "build/test_public.key";
    const char *secret_key = "build/test_secret.key";

    const uint8_t plaintext[] =
        "QuantumVault container integration test";

    size_t plaintext_len = sizeof(plaintext) - 1;

    uint8_t *container = NULL;
    size_t container_len = 0;

    printf("Step 1: Generating ML-KEM-768 keypair...\n");

    if (qv_generate_keypair(public_key, secret_key) != 0) {
        printf("FAIL: Keypair generation failed!\n");
        return 1;
    }

    printf("PASS: Keypair generated.\n");

    printf("Step 2: Encrypting test payload...\n");

    if (qv_encrypt_buffer(
            plaintext,
            plaintext_len,
            public_key,
            &container,
            &container_len) != 0) {

        printf("FAIL: Encryption failed!\n");
        return 1;
    }

    printf("PASS: Encryption function completed.\n");

    printf("Step 3: Checking container size...\n");

    size_t expected_len =
        QV_HEADER_SIZE + EXPECTED_KEM_LENGTH + plaintext_len;

    if (container_len != expected_len) {
        printf("FAIL: Unexpected container size.\n");
        printf("Expected: %zu, Actual: %zu\n",
               expected_len, container_len);
        qv_free_buffer(container);
        return 1;
    }

    printf("PASS: Container size verified.\n");

    printf("Step 4: Checking header fields...\n");

    if (memcmp(container + QV_OFFSET_MAGIC,
               QV_MAGIC, QV_MAGIC_SIZE) != 0) {
        printf("FAIL: Incorrect magic value.\n");
        qv_free_buffer(container);
        return 1;
    }

    if (container[QV_OFFSET_VERSION] != QV_FORMAT_VERSION ||
        container[QV_OFFSET_ALGORITHM] != QV_ALGORITHM_MLKEM768) {
        printf("FAIL: Incorrect version or algorithm.\n");
        qv_free_buffer(container);
        return 1;
    }

    if (container[QV_OFFSET_FLAGS] != 0 ||
        container[QV_OFFSET_FLAGS + 1] != 0) {
        printf("FAIL: Reserved flags are not zero.\n");
        qv_free_buffer(container);
        return 1;
    }

    if (read_u32_be(container + QV_OFFSET_KEM_LENGTH)
            != EXPECTED_KEM_LENGTH) {
        printf("FAIL: Incorrect KEM ciphertext length.\n");
        qv_free_buffer(container);
        return 1;
    }

    if (read_u32_be(container + QV_OFFSET_NONCE_LEN) != 0 ||
        read_u32_be(container + QV_OFFSET_TAG_LEN) != 0) {
        printf("FAIL: Unexpected nonce or tag length.\n");
        qv_free_buffer(container);
        return 1;
    }

    if (read_u64_be(container + QV_OFFSET_PAYLOAD_LEN)
            != plaintext_len) {
        printf("FAIL: Incorrect payload length.\n");
        qv_free_buffer(container);
        return 1;
    }

    printf("PASS: All header fields verified.\n");

    printf("Step 5: Checking container section boundaries...\n");

    if (QV_HEADER_SIZE + EXPECTED_KEM_LENGTH > container_len) {
        printf("FAIL: KEM ciphertext section is incomplete.\n");
        qv_free_buffer(container);
        return 1;
    }

    printf("PASS: Header and KEM ciphertext boundaries verified.\n");

    qv_free_buffer(container);

    printf("\nALL CONTAINER STRUCTURE TESTS PASSED!\n");

    printf("Temporary test keys are stored in build/.\n");

    return 0;
}
