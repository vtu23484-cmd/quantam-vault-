
#include "pqc_engine.h"
#include <oqs/oqs.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

/* ==========================================
   1. ML-KEM-768 KEYPAIR GENERATION
   ========================================== */



int qv_generate_keypair(const char *pub_key_path,
                        const char *sec_key_path) {

    if (!pub_key_path || !sec_key_path) {
        return -1;
    }

    OQS_KEM *kem = OQS_KEM_new(OQS_KEM_alg_ml_kem_768);

    if (!kem) {
        return -2;
    }

    /* Save lengths before freeing kem */
    size_t public_key_len = kem->length_public_key;
    size_t secret_key_len = kem->length_secret_key;

    uint8_t *pk = malloc(public_key_len);
    uint8_t *sk = malloc(secret_key_len);

    if (!pk || !sk) {
        free(pk);
        if (sk) {
            OQS_MEM_secure_free(sk, secret_key_len);
        }
        OQS_KEM_free(kem);
        return -3;
    }

    if (OQS_KEM_keypair(kem, pk, sk) != OQS_SUCCESS) {
        free(pk);
        OQS_MEM_secure_free(sk, secret_key_len);
        OQS_KEM_free(kem);
        return -4;
    }

    FILE *f_pub = fopen(pub_key_path, "wb");
    FILE *f_sec = fopen(sec_key_path, "wb");

    if (!f_pub || !f_sec) {
        if (f_pub) fclose(f_pub);
        if (f_sec) fclose(f_sec);

        free(pk);
        OQS_MEM_secure_free(sk, secret_key_len);
        OQS_KEM_free(kem);
        return -5;
    }

    size_t pub_written = fwrite(pk, 1, public_key_len, f_pub);
    size_t sec_written = fwrite(sk, 1, secret_key_len, f_sec);

    int pub_close = fclose(f_pub);
    int sec_close = fclose(f_sec);

    /* Check results before freeing anything */
    int write_failed =
        pub_written != public_key_len ||
        sec_written != secret_key_len ||
        pub_close != 0 ||
        sec_close != 0;

    free(pk);
    OQS_MEM_secure_free(sk, secret_key_len);
    OQS_KEM_free(kem);

    if (write_failed) {
        return -6;
    }

    return 0;
}



/* ==========================================
   2. BIG-ENDIAN SERIALIZATION
   ========================================== */

/* Write a 32-bit integer in big-endian format */

static void qv_write_u32_be(uint8_t *buffer,
                            uint32_t value) {

    buffer[0] = (uint8_t)(value >> 24);
    buffer[1] = (uint8_t)(value >> 16);
    buffer[2] = (uint8_t)(value >> 8);
    buffer[3] = (uint8_t)value;
}


/* Write a 64-bit integer in big-endian format */

static void qv_write_u64_be(uint8_t *buffer,
                            uint64_t value) {

    for (int i = 0; i < 8; i++) {

        buffer[i] =
            (uint8_t)(value >> (56 - (i * 8)));
    }
}


/* ==========================================
   3. QUANTUMVAULT HEADER GENERATION
   ========================================== */

int qv_build_header(uint8_t *header,
                    uint32_t kem_length,
                    uint32_t nonce_length,
                    uint32_t tag_length,
                    uint64_t payload_length) {

    if (!header) {
        return -1;
    }

    memset(header, 0, QV_HEADER_SIZE);

    /* Magic value: QVAULT1 */

    memcpy(header + QV_OFFSET_MAGIC,
           QV_MAGIC,
           QV_MAGIC_SIZE);

    /* Format version */

    header[QV_OFFSET_VERSION] =
        QV_FORMAT_VERSION;

    /* Algorithm identifier */

    header[QV_OFFSET_ALGORITHM] =
        QV_ALGORITHM_MLKEM768;

    /* Reserved flags remain zero */

    /* Store section lengths */

    qv_write_u32_be(
        header + QV_OFFSET_KEM_LENGTH,
        kem_length
    );

    qv_write_u32_be(
        header + QV_OFFSET_NONCE_LEN,
        nonce_length
    );

    qv_write_u32_be(
        header + QV_OFFSET_TAG_LEN,
        tag_length
    );

    qv_write_u64_be(
        header + QV_OFFSET_PAYLOAD_LEN,
        payload_length
    );

    return 0;
}


/* ==========================================
   4. ML-KEM ENCAPSULATION AND FILE OUTPUT
   ========================================== */

int qv_encrypt_buffer(const uint8_t *plaintext,
                      size_t plaintext_len,
                      const char *pub_key_path,
                      uint8_t **ciphertext_out,
                      size_t *ciphertext_len_out) {

    if (!pub_key_path ||
        !ciphertext_out ||
        !ciphertext_len_out ||
        (plaintext_len > 0 && !plaintext)) {

        return -1;
    }

    *ciphertext_out = NULL;
    *ciphertext_len_out = 0;

    OQS_KEM *kem =
        OQS_KEM_new(OQS_KEM_alg_ml_kem_768);

    if (!kem) {
        return -2;
    }

    if (kem->length_ciphertext > UINT32_MAX) {
        OQS_KEM_free(kem);
        return -3;
    }

    uint8_t *pk =
        malloc(kem->length_public_key);

    uint8_t *kem_ct =
        malloc(kem->length_ciphertext);

    uint8_t *shared_secret =
        malloc(kem->length_shared_secret);

    FILE *f_pub = fopen(pub_key_path, "rb");

    if (!f_pub || !pk || !kem_ct || !shared_secret) {

        if (f_pub) fclose(f_pub);

        free(pk);
        free(kem_ct);

        if (shared_secret) {
            OQS_MEM_secure_free(
                shared_secret,
                kem->length_shared_secret
            );
        }

        OQS_KEM_free(kem);

        return -4;
    }


    /* Read recipient public key */

    if (fread(pk, 1, kem->length_public_key, f_pub)
        != kem->length_public_key) {

        fclose(f_pub);

        free(pk);
        free(kem_ct);

        OQS_MEM_secure_free(
            shared_secret,
            kem->length_shared_secret
        );

        OQS_KEM_free(kem);

        return -5;
    }

    fclose(f_pub);


    /* Generate shared secret and KEM ciphertext */

    if (OQS_KEM_encaps(
            kem,
            kem_ct,
            shared_secret,
            pk
        ) != OQS_SUCCESS) {

        free(pk);
        free(kem_ct);

        OQS_MEM_secure_free(
            shared_secret,
            kem->length_shared_secret
        );

        OQS_KEM_free(kem);

        return -6;
    }


    /* Check output size for overflow */

    if (kem->length_ciphertext >
        SIZE_MAX - QV_HEADER_SIZE ||
        plaintext_len >
        SIZE_MAX - QV_HEADER_SIZE - kem->length_ciphertext) {

        free(pk);
        free(kem_ct);

        OQS_MEM_secure_free(
            shared_secret,
            kem->length_shared_secret
        );

        OQS_KEM_free(kem);

        return -7;
    }


    /* Calculate complete output size */

    size_t total_len =
        QV_HEADER_SIZE +
        kem->length_ciphertext +
        plaintext_len;


    uint8_t *out = malloc(total_len);

    if (!out) {

        free(pk);
        free(kem_ct);

        OQS_MEM_secure_free(
            shared_secret,
            kem->length_shared_secret
        );

        OQS_KEM_free(kem);

        return -8;
    }


    /* Generate 32-byte QuantumVault header */

    if (qv_build_header(
            out,
            (uint32_t)kem->length_ciphertext,
            0,
            0,
            (uint64_t)plaintext_len
        ) != 0) {

        free(out);
        free(pk);
        free(kem_ct);

        OQS_MEM_secure_free(
            shared_secret,
            kem->length_shared_secret
        );

        OQS_KEM_free(kem);

        return -9;
    }


    /* Store KEM ciphertext after header */

    memcpy(
        out + QV_HEADER_SIZE,
        kem_ct,
        kem->length_ciphertext
    );


    /*
       EXISTING EXPERIMENTAL XOR PAYLOAD.

       This is temporary and NOT secure file encryption.
       AES-256-GCM will replace this in a later development step.
    */

    for (size_t i = 0; i < plaintext_len; i++) {

        out[
            QV_HEADER_SIZE +
            kem->length_ciphertext +
            i
        ] =
            plaintext[i] ^
            shared_secret[
                i % kem->length_shared_secret
            ];
    }


    /* Return complete output buffer */

    *ciphertext_out = out;
    *ciphertext_len_out = total_len;


    /* Clean up memory */

    free(pk);
    free(kem_ct);

    OQS_MEM_secure_free(
        shared_secret,
        kem->length_shared_secret
    );

    OQS_KEM_free(kem);

    return 0;
}


/* ==========================================
   5. MEMORY CLEANUP
   ========================================== */

void qv_free_buffer(uint8_t *buffer) {

    free(buffer);
}
