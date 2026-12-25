#ifndef PQC_ENGINE_H
#define PQC_ENGINE_H

#include <stddef.h>
#include <stdint.h>

int qv_generate_keypair(const char *pub_key_path, const char *sec_key_path);

int qv_encrypt_buffer(const uint8_t *plaintext, size_t plaintext_len,
                      const char *pub_key_path,
                      uint8_t **ciphertext_out, size_t *ciphertext_len_out);

void qv_free_buffer(uint8_t *buffer);
/* QuantumVault file container format - Version 1 */

#define QV_MAGIC_SIZE 8
#define QV_HEADER_SIZE 32

#define QV_FORMAT_VERSION 1
#define QV_ALGORITHM_MLKEM768 1

#define QV_MAGIC "QVAULT1"

/* Header field offsets */
#define QV_OFFSET_MAGIC       0
#define QV_OFFSET_VERSION     8
#define QV_OFFSET_ALGORITHM   9
#define QV_OFFSET_FLAGS       10
#define QV_OFFSET_KEM_LENGTH  12
#define QV_OFFSET_NONCE_LEN   16
#define QV_OFFSET_TAG_LEN     20
#define QV_OFFSET_PAYLOAD_LEN 24
int qv_build_header(uint8_t *header,
                    uint32_t kem_length,
                    uint32_t nonce_length,
                    uint32_t tag_length,
                    uint64_t payload_length);
#endif // PQC_ENGINE_H
