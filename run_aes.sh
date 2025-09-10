#!/bin/bash
set -e

OUT="results_aes.csv"
MEAN_OUT="results_aes_means.csv"
FILE="alpine-standard-3.22.1-x86.iso"
RUNS=20

# Headers
echo "Algorithm,File,EncTime,DecTime" > "$OUT"
echo "Algorithm,File,MeanEncTime,MeanDecTime" > "$MEAN_OUT"

echo "[*] Compilando AES benchmark ..."
gcc benchmark_aes.c -O3 -march=native -lcrypto -o bench_aes

echo "[*] Ejecutando AES benchmark ($RUNS repeticiones por algoritmo) ..."
for i in $(seq 1 $RUNS); do
    ./bench_aes "$FILE" | tail -n +2 >> "$OUT"
done

# Calcular medias por algoritmo
for alg in $(cut -d',' -f1 "$OUT" | sort | uniq | grep AES); do
    awk -F',' -v alg="$alg" -v file="$FILE" '
        $1==alg {
            sum_enc += $3;
            sum_dec += $4;
            n++
        }
        END {
            if (n > 0) {
                printf "%s,%s,%.6f,%.6f\n", alg, file, sum_enc/n, sum_dec/n;
            }
        }
    ' "$OUT" >> "$MEAN_OUT"
done