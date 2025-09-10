#!/bin/bash
set -e

VARIANTS=("asconaead128" "ascon128av12" "ascon80pqv12")
OUT="results_ascon.csv"
MEAN_OUT="results_ascon_means.csv"
FILE="alpine-standard-3.22.1-x86.iso"
RUNS=20

# Headers
echo "Algorithm,File,EncTime,DecTime" > "$OUT"
echo "Algorithm,File,MeanEncTime,MeanDecTime" > "$MEAN_OUT"

for variant in "${VARIANTS[@]}"; do
    echo "[*] Compilando $variant ..."

    SRC_DIR="./ascon-c/crypto_aead/$variant/opt64"
    if [ ! -d "$SRC_DIR" ]; then
        echo "    -> $SRC_DIR no existe, saltando"
        continue
    fi

    gcc -I"$SRC_DIR" -I./ascon-c/tests \
        benchmark_ascon.c \
        "$SRC_DIR"/*.c \
        -O3 -march=native -lcrypto -o bench_ascon

    echo "[*] Ejecutando $variant $RUNS veces ..."
    for i in $(seq 1 $RUNS); do
        ./bench_ascon "$FILE" >> "$OUT"
    done

    # Calcular media usando awk
    awk -F',' -v alg="$variant" -v file="$FILE" '
        $1=="Ascon" {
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
