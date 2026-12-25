#!/usr/bin/env bash
set -euo pipefail

MOUNT_DIR="${1:-/tmp/qvault_mount}"
STORAGE_DIR="${2:-vault_storage}"

if ! mountpoint -q "$MOUNT_DIR" 2>/dev/null; then
    echo "[ERROR] $MOUNT_DIR is not mounted."
    echo "Usage: $0 [mount_dir] [storage_dir]"
    echo "Mount QuantumVault first, then re-run this benchmark."
    exit 1
fi

TMP_SRC=$(mktemp -d)
trap 'rm -rf "$TMP_SRC"' EXIT

echo "=== QuantumVault PQC Performance Benchmark ==="
echo "Mountpoint : $MOUNT_DIR"
echo "Storage Dir: $STORAGE_DIR"
echo ""
printf "%-10s | %-12s | %-12s | %-14s | %-10s\n" "Size" "Write (ms)" "Read (ms)" "Overhead (B)" "Integrity"
printf "%-10s-+-%-12s-+-%-12s-+-%-14s-+-%-10s\n" "----------" "------------" "------------" "--------------" "----------"

for LABEL_BYTES in "1KB:1024" "100KB:102400" "1MB:1048576"; do
    LABEL="${LABEL_BYTES%%:*}"
    BYTES="${LABEL_BYTES##*:}"
    SRC_FILE="$TMP_SRC/bench_${LABEL}.bin"
    VAULT_FILE="$MOUNT_DIR/bench_${LABEL}.bin"
    DISK_FILE="$STORAGE_DIR/bench_${LABEL}.bin.qvault"

    head -c "$BYTES" /dev/urandom > "$SRC_FILE"
    ORIG_HASH=$(sha256sum "$SRC_FILE" | awk '{print $1}')

    # Measure transparent encryption (write)
    T1=$(date +%s%3N)
    cp "$SRC_FILE" "$VAULT_FILE"
    T2=$(date +%s%3N)
    WRITE_MS=$((T2 - T1))

    # Measure transparent decryption (read)
    T3=$(date +%s%3N)
    READ_HASH=$(sha256sum "$VAULT_FILE" | awk '{print $1}')
    T4=$(date +%s%3N)
    READ_MS=$((T4 - T3))

    if [ "$ORIG_HASH" = "$READ_HASH" ]; then
        STATUS="PASS"
    else
        STATUS="FAIL"
    fi

    if [ -f "$DISK_FILE" ]; then
        DISK_SIZE=$(stat -c%s "$DISK_FILE")
        OVERHEAD=$((DISK_SIZE - BYTES))
    else
        OVERHEAD="N/A"
    fi

    printf "%-10s | %-12s | %-12s | %-14s | %-10s\n" "$LABEL" "${WRITE_MS} ms" "${READ_MS} ms" "$OVERHEAD" "$STATUS"

    rm -f "$VAULT_FILE" "$DISK_FILE" 2>/dev/null || true
done

echo ""
echo "=== Benchmark Complete ==="
