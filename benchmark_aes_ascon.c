#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

#include "api.h"
#include "ascon.h"





double get_time_sec() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

int main() {
    const int data_len = 1024*1024; // 1 MB
    unsigned char *data = malloc(data_len);
    RAND_bytes(data, data_len);

    // --- AES-128-CBC ---
    unsigned char aes_key[16], aes_iv[16];
    RAND_bytes(aes_key, sizeof(aes_key));
    RAND_bytes(aes_iv, sizeof(aes_iv));

    unsigned char *aes_ct = malloc(data_len + 16);
    unsigned char *aes_pt = malloc(data_len + 16);
    int outlen, tmplen;
    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();

    // Encryption
    EVP_EncryptInit_ex(ctx, EVP_aes_128_cbc(), NULL, aes_key, aes_iv);
    double start = get_time_sec();
    EVP_EncryptUpdate(ctx, aes_ct, &outlen, data, data_len);
    EVP_EncryptFinal_ex(ctx, aes_ct + outlen, &tmplen);
    double enc_time = get_time_sec() - start;
    printf("AES-CBC encryption: %.6f s\n", enc_time);

    // Decryption
    EVP_DecryptInit_ex(ctx, EVP_aes_128_cbc(), NULL, aes_key, aes_iv);
    start = get_time_sec();
    EVP_DecryptUpdate(ctx, aes_pt, &outlen, aes_ct, data_len);
    EVP_DecryptFinal_ex(ctx, aes_pt + outlen, &tmplen);
    double dec_time = get_time_sec() - start;
    printf("AES-CBC decryption: %.6f s\n", dec_time);

    EVP_CIPHER_CTX_free(ctx);

    // --- Ascon-128 ---
    unsigned char ascon_key[16], ascon_nonce[16];
    RAND_bytes(ascon_key, sizeof(ascon_key));
    RAND_bytes(ascon_nonce, sizeof(ascon_nonce));

    unsigned char *ascon_ct = malloc(data_len + 16); // +16 para el tag
    unsigned char *ascon_pt = malloc(data_len);
    unsigned char tag[16]; // tag de 16 bytes

    // Encryption
    start = get_time_sec();
    ascon_aead_encrypt(
        tag,               // tag output
        ascon_ct,          // ciphertext output
        data,              // plaintext input
        data_len,          // plaintext length
        NULL, 0,           // associated data y su longitud
        ascon_nonce,       // nonce
        ascon_key          // key
    );
    enc_time = get_time_sec() - start;
    printf("Ascon-128 encryption: %.6f s\n", enc_time);

    // Decryption
    start = get_time_sec();
    int ret = ascon_aead_decrypt(
        ascon_pt,          // plaintext output
        tag,               // tag input
        ascon_ct,          // ciphertext input
        data_len,          // ciphertext length
        NULL, 0,           // associated data y su longitud
        ascon_nonce,       // nonce
        ascon_key          // key
    );
    dec_time = get_time_sec() - start;
    if(ret != 0) {
        printf("Ascon decryption failed!\n");
    } else {
        printf("Ascon-128 decryption: %.6f s\n", dec_time);
    }

    free(data); free(aes_ct); free(aes_pt);
    free(ascon_ct); free(ascon_pt);
    return 0;
}
