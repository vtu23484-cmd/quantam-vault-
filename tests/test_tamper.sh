#!/usr/bin/env bash
set -euo pipefail

MOUNT_DIR="${1:-/tmp/qvault_mount}"
STORAGE_DIR="${2:-vault_storage}"
TEST_NAME="tamper_test.txt"
VAULT_FILE="$MOUNT_DIR/$TEST_NAME"
DISK_FILE="$STORAGE_DIR/${TEST_NAME}.qvault"
SECRET_MSG="QuantumVault Integrity Check - Do Not Modify"

if ! mountpoint -q "$MOUNT_DIR" 2>/dev/null; then
    echo "[ERROR] $MOUNT_DIR is not mounted."
    echo "Usage: $0 [mount_dir] [storage_dir]"
    exit 1
fi

cleanup() {
    rm -f "$VAULT_FILE" "$DISK_FILE" 2>/dev/null || true
}
trap cleanup EXIT

echo "=== QuantumVault Ciphertext Tamper-Detection Test ==="

# 1. Write plaintext file through FUSE
echo "$SECRET_MSG" > "$VAULT_FILE"

if [ ! -f "$DISK_FILE" ]; then
    echo "[FAIL] Expected encrypted file not found at $DISK_FILE"
    exit 1
fi
echo "[PASS] Encrypted file created on disk: $DISK_FILE"

# 2. Verify clean read succeeds
READ_BEFORE=$(cat "$VAULT_FILE")
if [ "$READ_BEFORE" = "$SECRET_MSG" ]; then
    echo "[PASS] Unmodified file decrypted and verified."
else
    echo "[FAIL] Clean read did not match original plaintext."
    exit 1
fi

# 3. Flip a single byte inside the .qvault file on disk to simulate tampering
python3 -c "
p = '$DISK_FILE'
data = bytearray(open(p, 'rb').read())
idx = min(len(data) - 1, 64)
data[idx] ^= 0xFF
open(p, 'wb').write(data)
"
echo "[INFO] Flipped 1 byte in $DISK_FILE to simulate disk tampering."

# 4. Attempt to read the tampered file through FUSE
if READ_AFTER=$(cat "$VAULT_FILE" 2>/dev/null); then
    if [ "$READ_AFTER" != "$SECRET_MSG" ]; then
        echo "[PASS] Tampering altered/invalidated decrypted output (plaintext no longer matches)."
    else
        echo "[FAIL] Tampered file still returned original plaintext!"
        exit 1
    fi
else
    echo "[PASS] Tampered file read was rejected by QuantumVault (integrity check triggered)."
fi

echo "=== Tamper-Detection Test Complete ==="
