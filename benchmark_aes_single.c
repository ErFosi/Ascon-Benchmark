#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <openssl/evp.h>
#include <openssl/rand.h>

// Usa clock_gettime para medir tiempos
double get_time_sec() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Uso: %s <archivo>\n", argv[0]);
        return 1;
    }

    // Abrir archivo completo en memoria
    FILE *f = fopen(argv[1], "rb");
    if (!f) { perror("fopen"); return 1; }
    fseek(f, 0, SEEK_END);
    size_t data_len = ftell(f);
    fseek(f, 0, SEEK_SET);
    unsigned char *data = malloc(data_len);
    fread(data, 1, data_len, f);
    fclose(f);

    // Cifrador definido en compilación (-DALGO y -DNAME)
    const EVP_CIPHER *cipher = ALGO();
    const char *cipher_name = NAME;

    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    int key_len = EVP_CIPHER_key_length(cipher);
    int iv_len = EVP_CIPHER_iv_length(cipher);

    unsigned char *key = malloc(key_len);
    unsigned char *iv  = malloc(iv_len);
    RAND_bytes(key, key_len);
    RAND_bytes(iv, iv_len);

    unsigned char *ct = malloc(data_len + EVP_CIPHER_block_size(cipher));
    unsigned char *pt = malloc(data_len + EVP_CIPHER_block_size(cipher));
    int outlen, tmplen;

    // --- Encrypt ---
    EVP_EncryptInit_ex(ctx, cipher, NULL, key, iv);
    double start = get_time_sec();
    EVP_EncryptUpdate(ctx, ct, &outlen, data, data_len);
    EVP_EncryptFinal_ex(ctx, ct + outlen, &tmplen);
    double enc_time = get_time_sec() - start;

    // --- Decrypt ---
    EVP_DecryptInit_ex(ctx, cipher, NULL, key, iv);
    start = get_time_sec();
    EVP_DecryptUpdate(ctx, pt, &outlen, ct, data_len);
    EVP_DecryptFinal_ex(ctx, pt + outlen, &tmplen);
    double dec_time = get_time_sec() - start;

    // CSV
    printf("%s,%s,%.6f,%.6f\n",
           cipher_name, argv[1], enc_time, dec_time);

    EVP_CIPHER_CTX_free(ctx);
    free(key); free(iv); free(ct); free(pt); free(data);
    return 0;
}
