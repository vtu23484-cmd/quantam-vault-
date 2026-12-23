#!/usr/bin/env bash
set -euo pipefail

echo "=== QuantumVault Security & Environment Audit ==="

if ldconfig -p | grep -q liboqs; then
    echo "[PASS] liboqs shared library found in system linker cache."
else
    echo "[WARN] liboqs not found in ldconfig cache (check /usr/local/lib)."
fi

if command -v fusermount3 >/dev/null 2>&1; then
    echo "[PASS] fusermount3 is installed."
else
    echo "[FAIL] fusermount3 is missing. Install fuse3."
    exit 1
fi

if [ -f .gitignore ] && grep -qE "vault_keys|\.key" .gitignore; then
    echo "[PASS] Private key paths are protected in .gitignore."
else
    echo "[WARN] Ensure private key directories are listed in .gitignore."
fi

SAMPLE_FILE=$(find . -maxdepth 3 -name "*.qvault" 2>/dev/null | head -n 1 || true)
if [ -n "$SAMPLE_FILE" ]; then
    if openssl enc -aes-256-cbc -d -pass pass:test -in "$SAMPLE_FILE" >/dev/null 2>&1; then
        echo "[FAIL] OpenSSL unexpectedly decrypted $SAMPLE_FILE!"
        exit 1
    else
        echo "[PASS] Classical OpenSSL decryption rejected $SAMPLE_FILE."
    fi
else
    echo "[INFO] No .qvault sample file found yet; mount vault and write a file to test."
fi

echo "=== Audit Complete ==="
