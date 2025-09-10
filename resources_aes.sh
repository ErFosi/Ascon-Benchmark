#!/bin/bash
set -e

FILE="alpine-standard-3.22.1-x86.iso"
OUT="results_aes_system.csv"
REPEATS=100

# AES algorithms
CIPHERS=("AES-128-CBC" "AES-192-CBC" "AES-256-CBC" "AES-128-CTR" "AES-192-CTR" "AES-256-CTR" "AES-128-GCM" "AES-192-GCM" "AES-256-GCM")

# CSV Header
echo "Algorithm,File,EncTime,DecTime,UserTime,SystemTime,MaxMemKB" > $OUT

for cipher in "${CIPHERS[@]}"; do
    echo "[*] Running $cipher $REPEATS times..."
    ENC_SUM=0
    DEC_SUM=0
    UT_SUM=0
    ST_SUM=0
    MEM_SUM=0

    for i in $(seq 1 $REPEATS); do
        # Run benchmark and capture output
        OUTPUT=$(/usr/bin/time -v ./bench_aes "$FILE" "$cipher" 2>&1)
        
        # Extract encryption/decryption time from the bench output
        ENC=$(echo "$OUTPUT" | grep "^$cipher" | cut -d',' -f3)
        DEC=$(echo "$OUTPUT" | grep "^$cipher" | cut -d',' -f4)

        # Extract system info from /usr/bin/time output
        UT=$(echo "$OUTPUT" | awk '/User time \(seconds\)/ {print $NF}')
        ST=$(echo "$OUTPUT" | awk '/System time \(seconds\)/ {print $NF}')
        MEM=$(echo "$OUTPUT" | awk '/Maximum resident set size/ {print $NF}')

        # Append this run to CSV
        echo "$cipher,$FILE,$ENC,$DEC,$UT,$ST,$MEM" >> $OUT

        # Sum for averages
        ENC_SUM=$(echo "$ENC_SUM + $ENC" | bc -l)
        DEC_SUM=$(echo "$DEC_SUM + $DEC" | bc -l)
        UT_SUM=$(echo "$UT_SUM + $UT" | bc -l)
        ST_SUM=$(echo "$ST_SUM + $ST" | bc -l)
        MEM_SUM=$(echo "$MEM_SUM + $MEM" | bc -l)
    done

    # Compute averages
    ENC_AVG=$(echo "$ENC_SUM / $REPEATS" | bc -l)
    DEC_AVG=$(echo "$DEC_SUM / $REPEATS" | bc -l)
    UT_AVG=$(echo "$UT_SUM / $REPEATS" | bc -l)
    ST_AVG=$(echo "$ST_SUM / $REPEATS" | bc -l)
    MEM_AVG=$(echo "$MEM_SUM / $REPEATS" | bc -l)

    # Append averages to CSV
    echo "$cipher,AVG,$ENC_AVG,$DEC_AVG,$UT_AVG,$ST_AVG,$MEM_AVG" >> $OUT
done

echo "[*] Benchmark completed. Results saved in $OUT"
