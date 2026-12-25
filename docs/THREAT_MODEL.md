# QuantumVault — Threat Model & Security Analysis

## 1. Security Objectives
QuantumVault protects sensitive local files on Linux against both classical adversaries and future cryptographically relevant quantum computers (CRQCs) by enforcing:
* **Post-Quantum Confidentiality:** Files at rest are encrypted using NIST-standardized **CRYSTALS-Kyber (ML-KEM-768)** via `liboqs`.
* **Integrity & Tamper Evidence:** Unauthorized modification of `.qvault` files on disk is detected via **CRYSTALS-Dilithium (ML-DSA)** digital signatures.
* **Memory Safety & Key Hygiene:** Userspace filesystem operations are implemented in **Rust (FUSE)**, while sensitive key material in C/Rust is protected from swap leakage and wiped after use (`mlock` / `explicit_bzero`).

---

## 2. Threat Matrix & Mitigations

| Threat / Attack Vector | Adversary Capability | QuantumVault Mitigation |
| :--- | :--- | :--- |
| **Harvest Now, Decrypt Later (HNDL)** | Attacker steals `.qvault` files today and stores them until quantum computers can run Shor's Algorithm. | Replaces RSA/ECC key exchange with lattice-based **ML-KEM-768**, resisting known quantum attacks. |
| **Physical Disk Theft / Offline Forensics** | Attacker extracts the hard drive or inspects `vault_storage/` directly without mounting FUSE. | Zero plaintext touches disk; `vault_storage/*.qvault` stores only KEM ciphertext + encrypted payload. Classical tools (e.g., OpenSSL) fail to parse or decrypt it. |
| **Ciphertext Tampering / Bit-Flipping** | Attacker modifies bytes inside a `.qvault` file on disk to corrupt or inject data. | Digital signature verification (**CRYSTALS-Dilithium**) and decapsulation checks invalidate tampered files before returning plaintext on `read()`. |
| **Memory Scraping & Swap File Leakage** | Sensitive private keys or shared secrets remain in RAM or get paged to disk swap space. | `mlock()` locks key buffers in physical RAM; `explicit_bzero()` / `OQS_MEM_secure_free()` zeroes buffers immediately after cryptographic operations. |
| **Memory Corruption Bugs in Filesystem** | Buffer overflows or use-after-free bugs in the filesystem layer. | Virtual filesystem logic is written in memory-safe **Rust (`fuser`)**, isolating `unsafe` calls strictly to the minimal C FFI boundary (`ffi.rs`). |
| **Accidental Secret Exposure in Git** | Private keys (`vault_keys/`) or encrypted payloads committed to a public repository. | Key and storage directories are excluded in `.gitignore` and audited via `scripts/verify_vault.sh`. |

---

## 3. Out-of-Scope Threats (Assumptions)
* **Compromised Root / Kernel:** If an attacker already has `root` access while the vault is actively mounted, they can read files directly through the live `/tmp/qvault_mount` mountpoint.
* **Side-Channel Hardware Attacks:** Physical power-analysis or electromagnetic attacks against the host CPU are outside the scope of this userspace prototype.

---

## 4. Verification Tooling
* **Environment & OpenSSL Audit:** `./scripts/verify_vault.sh`
* **Latency & Overhead Benchmark:** `./scripts/benchmark.sh`
* **Disk Tamper-Detection Test:** `./tests/test_tamper.sh`
