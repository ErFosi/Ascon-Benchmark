#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <openssl/rand.h>

// Ascon headers
#include "api.h"
#include "ascon.h"

// Definiciones para Ascon-128 (si no vienen de api.h)
#ifndef CRYPTO_KEYBYTES
#define CRYPTO_KEYBYTES 16
#endif
#ifndef CRYPTO_NPUBBYTES
#define CRYPTO_NPUBBYTES 16
#endif
#ifndef CRYPTO_ABYTES
#define CRYPTO_ABYTES 16
#endif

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

    // Leer fichero
    FILE *f = fopen(argv[1], "rb");
    if (!f) {
        perror("Error abriendo archivo");
        return 1;
    }
    fseek(f, 0, SEEK_END);
    long data_len = ftell(f);
    fseek(f, 0, SEEK_SET);
    unsigned char *data = malloc(data_len);
    if (fread(data, 1, data_len, f) != data_len) {
        fprintf(stderr, "Error leyendo archivo\n");
        fclose(f);
        free(data);
        return 1;
    }
    fclose(f);

    // Clave y nonce
    unsigned char key[CRYPTO_KEYBYTES];
    unsigned char nonce[CRYPTO_NPUBBYTES];
    RAND_bytes(key, sizeof(key));
    RAND_bytes(nonce, sizeof(nonce));

    // Buffers de cifrado y descifrado
    unsigned char *ct = malloc(data_len + CRYPTO_ABYTES);
    unsigned char *pt = malloc(data_len);
    unsigned long long clen, mlen;

    // Encrypt
    double start = get_time_sec();
    crypto_aead_encrypt(ct, &clen, data, data_len, NULL, 0, NULL, nonce, key);
    double enc_time = get_time_sec() - start;

    // Decrypt
    start = get_time_sec();
    int ret = crypto_aead_decrypt(pt, &mlen, NULL, ct, clen, NULL, 0, nonce, key);
    double dec_time = get_time_sec() - start;

    if (ret != 0) {
        printf("Ascon decryption failed!\n");
    } else {
        // CSV: Algoritmo, archivo, tiempo cifrado, tiempo descifrado
        printf("Ascon,%s,%.6f,%.6f\n", argv[1], enc_time, dec_time);
    }

    free(data);
    free(ct);
    free(pt);
    return 0;
}