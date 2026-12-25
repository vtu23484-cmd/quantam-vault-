#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "pqc_engine.h"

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
    uint8_t header[QV_HEADER_SIZE];

    if (qv_build_header(header, 1088, 12, 16, 500) != 0) {
        printf("FAIL: Header generation\n");
        return 1;
    }

    if (memcmp(header, "QVAULT1", 8) != 0) {
        printf("FAIL: Magic value\n");
        return 1;
    }

    if (header[QV_OFFSET_VERSION] != 1) {
        printf("FAIL: Version\n");
        return 1;
    }

    if (header[QV_OFFSET_ALGORITHM] != 1) {
        printf("FAIL: Algorithm ID\n");
        return 1;
    }

    if (header[10] != 0 || header[11] != 0) {
        printf("FAIL: Reserved flags\n");
        return 1;
    }

    if (read_u32_be(header + QV_OFFSET_KEM_LENGTH) != 1088) {
        printf("FAIL: KEM length\n");
        return 1;
    }

    if (read_u32_be(header + QV_OFFSET_NONCE_LEN) != 12) {
        printf("FAIL: Nonce length\n");
        return 1;
    }

    if (read_u32_be(header + QV_OFFSET_TAG_LEN) != 16) {
        printf("FAIL: Tag length\n");
        return 1;
    }

    if (read_u64_be(header + QV_OFFSET_PAYLOAD_LEN) != 500) {
        printf("FAIL: Payload length\n");
        return 1;
    }

    printf("PASS: All 32-byte header fields verified!\n");

    return 0;
}
