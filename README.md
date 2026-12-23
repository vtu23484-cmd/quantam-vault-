# QuantumVault — Post-Quantum Encrypted Local Filesystem

QuantumVault is an **experimental Linux filesystem prototype** that explores how post-quantum cryptography can be connected to file operations through a userspace filesystem.

The project combines:

- **Rust and FUSE** for the virtual filesystem interface.
- **C and Open Quantum Safe (`liboqs`)** for post-quantum key operations.
- **ML-KEM-768** (formerly CRYSTALS-Kyber) to establish a shared secret.
- A Rust-to-C **Foreign Function Interface (FFI)** bridge to connect the filesystem and cryptographic engine.

The current demonstration focuses on the write path: a file is written into the mounted directory, the FUSE `write()` callback invokes the C engine through FFI, and a corresponding `.qvault` backing file is created in `vault_storage/`.

> **Prototype and security notice:** This is an academic proof of concept, not a production-ready secure filesystem. ML-KEM-768 is a key-encapsulation mechanism; it does not directly encrypt arbitrary file contents. The current C implementation places an ML-KEM encapsulation ciphertext before a payload transformed using a repeated-XOR operation with the derived shared secret. This is experimental and is **not authenticated encryption or a secure file-encryption construction**. Transparent decryption on read is not implemented. Do not use QuantumVault to store real confidential or sensitive data.

---

## Contents

- [Project objectives](#project-objectives)
- [Current implementation](#current-implementation)
- [Architecture and data flow](#architecture-and-data-flow)
- [Technologies](#technologies)
- [Repository structure](#repository-structure)
- [Prerequisites](#prerequisites)
- [Installation and setup](#installation-and-setup)
- [Build](#build)
- [Run and mount](#run-and-mount)
- [Demonstration and verification](#demonstration-and-verification)
- [Unmount](#unmount)
- [Makefile commands](#makefile-commands)
- [Troubleshooting](#troubleshooting)
- [Security notes and limitations](#security-notes-and-limitations)
- [Planned work](#planned-work)
- [Week 1 — Implementation report](#week-1--implementation-report)
- [Week 2 — Implementation report](#week-2--implementation-report)

---

## Project objectives

1. Explore post-quantum cryptography using the Open Quantum Safe library.
2. Build a Linux userspace filesystem using Rust and FUSE.
3. Connect Rust filesystem callbacks to a C cryptographic library using FFI.
4. Intercept file write operations and create corresponding `.qvault` backing files.
5. Establish a foundation for future authenticated encryption, decryption, and more complete filesystem handling.

## Current implementation

The following behavior has been implemented and demonstrated in the current Ubuntu development environment:

- A C shared library is compiled as `build/libpqc_engine.so`.
- The Rust FUSE application is built with Cargo.
- The filesystem mounts at `/tmp/qvault_mount`.
- The mounted filesystem exposes a built-in diagnostic file named `hello.txt`.
- A file written into the mount is handled by the FUSE `create()` and `write()` callbacks.
- The Rust code calls the C encryption routine through FFI.
- The C routine uses ML-KEM-768 encapsulation and the current experimental payload transformation.
- The resulting bytes are written to `vault_storage/<filename>.qvault`.

**Verified during the local mid-week demonstration:** `make` completed successfully; `make mount` mounted the filesystem after the mountpoint permissions were corrected; `mountpoint` confirmed the mount; writing a test file created its `.qvault` backing file; `xxd` displayed its binary contents; and a search for the exact sample plaintext string did not find that string in the backing file.

These checks demonstrate the current write-path behavior. They do not, by themselves, prove cryptographic security, authenticated encryption, or successful decryption.

## Architecture and data flow

```mermaid
flowchart TD
    A[User writes a file] --> B[QuantumVault mount point]
    B --> C[Rust FUSE create and write callbacks]
    C --> D[Rust to C FFI bridge]
    D --> E[C cryptographic engine]
    E --> F[liboqs ML-KEM-768 encapsulation]
    F --> G[Experimental payload transformation]
    G --> H[vault_storage / filename.qvault]
    I[vault_keys / public.key] --> E
    J[vault_keys / secret.key - retained for future decapsulation]:::note
    classDef note fill:#f5f5f5,stroke:#999,color:#333
```

### Component responsibilities

| Component | Responsibility |
|---|---|
| FUSE | Provides the userspace filesystem interface and receives file operations. |
| Rust application | Implements filesystem callbacks such as `create()`, `open()`, and `write()`. |
| FFI bridge | Allows Rust to call functions exported by the C shared library. |
| C cryptographic engine | Uses `liboqs` and ML-KEM-768 for key encapsulation and performs the current experimental payload transformation. |
| `vault_keys/` | Stores the ML-KEM public and secret key files. The current write path reads the public key for encapsulation; the secret key is not yet used by a decryption path. |
| `vault_storage/` | Stores the `.qvault` backing files generated by write operations. |

## Technologies

| Technology | Use in this project |
|---|---|
| Ubuntu Linux | Development and runtime environment |
| Rust | FUSE filesystem implementation |
| C | Cryptographic engine |
| FUSE 3 | Userspace filesystem support |
| Open Quantum Safe (`liboqs`) | Post-quantum cryptographic API |
| ML-KEM-768 | Key encapsulation mechanism |
| Cargo | Rust build system |
| GNU Make | Build and run automation |
| GCC and CMake | C and `liboqs` compilation |

## Repository structure

```text
2nd-Months-Cyber-Security-Project-Progress-Report-Weeks-1-4-Batch-22/
├── docs/                         # Project documentation
├── src/
│   ├── pqc_engine.c              # C cryptographic implementation
│   ├── pqc_engine.h              # C function declarations
│   └── quantumvault_fuse/
│       ├── Cargo.toml             # Rust dependencies
│       ├── build.rs               # FFI/build integration
│       └── src/
│           ├── main.rs            # FUSE filesystem implementation
│           └── ffi.rs             # Rust-to-C function declarations/wrappers
├── Makefile                      # Build, mount, unmount, and clean targets
├── .gitignore                    # Ignores generated files and key material
└── README.md
```

The following directories/files are created during building or running and may not exist in a fresh clone:

```text
build/libpqc_engine.so
src/quantumvault_fuse/target/
vault_keys/public.key
vault_keys/secret.key
vault_storage/*.qvault
/tmp/qvault_mount/
```

---

## Prerequisites

The commands below are intended for Ubuntu Linux with working FUSE support. A virtual machine running Ubuntu can also be used, provided FUSE is available to the guest system.

Install the system packages:

```bash
sudo apt update
sudo apt install -y \
    build-essential \
    cmake \
    ninja-build \
    libssl-dev \
    libfuse3-dev \
    fuse3 \
    pkg-config \
    git \
    curl \
    xxd
```

### Install Rust

Install Rust using `rustup`:

```bash
curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh -s -- -y
```

Load the Rust environment into the current terminal:

```bash
source "$HOME/.cargo/env"
```

Check the installation:

```bash
rustc --version
cargo --version
```

### Build and install `liboqs`

The C engine uses the `liboqs` API. Build and install the library from the Open Quantum Safe repository:

```bash
git clone --depth 1 https://github.com/open-quantum-safe/liboqs.git /tmp/liboqs
cmake -S /tmp/liboqs \
      -B /tmp/liboqs/build \
      -DBUILD_SHARED_LIBS=ON \
      -DCMAKE_INSTALL_PREFIX=/usr/local
cmake --build /tmp/liboqs/build --parallel
sudo cmake --install /tmp/liboqs/build
sudo ldconfig
```

The project requires a `liboqs` build that provides the ML-KEM-768 API used in `src/pqc_engine.c` (`OQS_KEM_alg_ml_kem_768`).

---

## Installation and setup

Clone the repository:

```bash
git clone https://github.com/vtu23484-cmd/2nd-Months-Cyber-Security-Project-Progress-Report-Weeks-1-4-Batch-22.git
```

Enter the project directory:

```bash
cd 2nd-Months-Cyber-Security-Project-Progress-Report-Weeks-1-4-Batch-22
```

Make sure the corrected Makefile is present. GNU Make requires each recipe command below a target to begin with a real TAB character. If `make` reports `missing separator`, inspect the recipe indentation in the Makefile.

## Build

From the repository root, run:

```bash
make
```

The `all` target:

1. Creates the `build/` directory.
2. Compiles `src/pqc_engine.c` as `build/libpqc_engine.so` and links it with `liboqs`.
3. Builds the Rust FUSE application using Cargo.

A successful build in the tested environment showed the GCC shared-library compilation followed by Cargo reporting that the `quantumvault_fuse` development profile had finished.

## Run and mount

Create the mountpoint (the Makefile also creates it when running the mount target):

```bash
mkdir -p /tmp/qvault_mount
```

Start the filesystem as your **normal Ubuntu user**:

```bash
make mount
```

Do **not** run `sudo make mount`. FUSE should be launched by the user who owns the mountpoint.

The expected startup message is similar to:

```text
[+] Mounting QuantumVault Read/Write FUSE at: /tmp/qvault_mount
```

Keep this terminal open while the filesystem is mounted. The FUSE application runs in the foreground.

### Mountpoint permission fix

If you previously created `/tmp/qvault_mount` using `sudo mkdir`, it may be owned by `root`. If FUSE reports `user has no write access to mountpoint`, correct the ownership:

```bash
sudo chown "$USER":"$(id -gn)" /tmp/qvault_mount
```

Then run `make mount` again as your normal user.

## Demonstration and verification

Use two terminal windows:

- **Terminal 1:** run `make mount` and leave it running.
- **Terminal 2:** execute the verification and demonstration commands below from the repository root.

### 1. Confirm that the mount is active

```bash
mountpoint /tmp/qvault_mount
```

Expected output:

```text
/tmp/qvault_mount is a mountpoint
```

List the virtual directory:

```bash
ls -la /tmp/qvault_mount
```

The built-in diagnostic file should be visible:

```bash
cat /tmp/qvault_mount/hello.txt
```

Expected output:

```text
Hello World from QuantumVault FUSE!
```

### 2. Write a test file through the mount

In Terminal 2, from the repository root, create a fresh filename and sample message:

```bash
DEMO_NAME="midweek_review_$(date +%s).txt"
DEMO_TEXT="QuantumVault mid-week demonstration"
printf '%s\n' "$DEMO_TEXT" > "/tmp/qvault_mount/$DEMO_NAME"
echo "Created: $DEMO_NAME"
```

The write is sent to the FUSE filesystem. The current `write()` callback calls the Rust-to-C FFI wrapper and the C processing routine.

### 3. Check the backing file

```bash
ls -lh vault_storage/
ls -lh "vault_storage/${DEMO_NAME}.qvault"
```

The expected backing filename is:

```text
vault_storage/<demonstration-filename>.qvault
```

### 4. Inspect the backing file in hexadecimal

```bash
xxd "vault_storage/${DEMO_NAME}.qvault" | head -n 10
```

This displays the backing file as hexadecimal bytes. It is useful for inspecting the binary output, but hexadecimal output alone does not establish cryptographic security.

### 5. Check for the exact sample plaintext string

```bash
if grep -aFq "$DEMO_TEXT" "vault_storage/${DEMO_NAME}.qvault"; then
    echo "Original plaintext string found in backing file"
else
    echo "Exact original plaintext string not found"
fi
```

An output saying the exact string was not found confirms only that this exact byte sequence is not present in the backing file. It is not a substitute for a cryptographic security test.

### 6. Check key-file presence and permissions

```bash
ls -ld vault_keys
ls -l vault_keys/
```

The expected key filenames are:

```text
vault_keys/public.key
vault_keys/secret.key
```

The application creates the keypair if `public.key` is absent. If it already exists, the current startup code does not generate a fresh keypair on every mount.

Restrict access to the key directory and secret key:

```bash
chmod 700 vault_keys
chmod 600 vault_keys/secret.key
chmod 644 vault_keys/public.key
```

Verify again:

```bash
ls -ld vault_keys
ls -l vault_keys/
```

The secret key should show owner-only read/write permission (`-rw-------`), and the key directory should show owner-only access (`drwx------`). Never print the contents of `secret.key` or commit it to source control.

### 7. Optional Git ignore check

The repository `.gitignore` includes `vault_keys/` and generated storage/build paths. Check that key files are not tracked:

```bash
git ls-files vault_keys/
git status --short --ignored vault_keys/
```

An empty `git ls-files vault_keys/` output means no files in that directory are currently tracked in the checked-out Git index. The `!! vault_keys/` status indicates that Git is ignoring the directory. This local check alone does not prove that key material was never committed in any remote or previous repository history.

## Unmount

When the demonstration is complete, run this from Terminal 2:

```bash
make unmount
```

Alternatively:

```bash
fusermount3 -u /tmp/qvault_mount
```

Confirm that it is no longer mounted:

```bash
mountpoint /tmp/qvault_mount
```

The command should report that the directory is not a mountpoint.

---

## Makefile commands

Run these commands from the repository root:

| Command | Description |
|---|---|
| `make` | Builds the C shared library and Rust FUSE application. |
| `make fuse` | Builds the Rust FUSE application after the C library dependency. |
| `make mount` | Builds the project, creates the mountpoint if needed, and starts FUSE. |
| `make unmount` | Unmounts `/tmp/qvault_mount`. |
| `make clean` | Removes the generated C build directory and Cargo build output. |

## Troubleshooting

### `Makefile: ... missing separator`

GNU Make requires every recipe command under a target to begin with a literal TAB, not spaces. Inspect the file with:

```bash
sed -n 'l' Makefile
```

A recipe line should display `\t` at the beginning, for example:

```text
build/libpqc_engine.so: src/pqc_engine.c src/pqc_engine.h$
\tmkdir -p build$
```

### `user has no write access to mountpoint`

Check mountpoint ownership:

```bash
ls -ld /tmp/qvault_mount
```

If it is owned by `root`, run:

```bash
sudo chown "$USER":"$(id -gn)" /tmp/qvault_mount
```

Then run `make mount` without `sudo`.

### `cannot find -loqs` or a shared-library loading error

Confirm that `liboqs` was installed and refresh the dynamic linker cache:

```bash
sudo ldconfig
ldconfig -p | grep oqs
```

The project mount command sets `LD_LIBRARY_PATH=../../build:/usr/local/lib` while starting the Rust application. If `liboqs` was installed somewhere else, adjust the library path to the actual installation location.

### Mountpoint is already in use

Check whether it is currently mounted:

```bash
mountpoint /tmp/qvault_mount
```

If it is mounted, unmount it before starting another instance:

```bash
make unmount
```

---

## Security notes and limitations

The current implementation is an academic prototype and has important limitations:

1. **ML-KEM-768 is not file encryption.** It establishes a shared secret using encapsulation. The current code then uses an experimental repeated-XOR transformation for the payload.
2. **No authenticated encryption.** The current payload transformation does not provide the integrity/authenticity guarantees expected from a secure file-encryption construction.
3. **No transparent decryption on read.** The FUSE `read()` callback currently returns the built-in diagnostic file for `hello.txt`; for other virtual files it returns an empty response. Files written through the mount cannot currently be transparently read back as plaintext.
4. **Write handling is incomplete.** The current callback processes each write request as a separate operation and writes the result to the backing path. Multi-chunk writes, offsets, append behavior, truncation, and robust persistence need further development and testing.
5. **Key handling needs improvement.** The current C key-generation code writes key files, but secure file creation permissions and a robust key lifecycle need to be enforced and tested.
6. **Metadata is not persistent.** The current virtual file metadata is held in memory and is not reconstructed from the backing storage after a restart.
7. **No production security claim.** A binary-looking backing file or a failed plaintext string search does not prove that the data is cryptographically secure.

Do not store real private, confidential, or sensitive information in this prototype.

## Planned work

- Replace the experimental XOR payload transformation with a standard authenticated encryption algorithm.
- Use ML-KEM-768 only to establish or encapsulate key material for the symmetric encryption layer.
- Implement secure decapsulation and transparent decryption in the FUSE read path.
- Correctly handle partial writes, offsets, appends, truncation, and multi-write files.
- Persist and reconstruct filesystem metadata.
- Improve key creation permissions, storage, rotation, and error handling.
- Add tests for correctness, tampering, file sizes, failure cases, and performance.

---

# Week 1 — Implementation report

## 1. Introduction

QuantumVault is designed to explore protection of locally stored files against the "Harvest Now, Decrypt Later" threat model through post-quantum cryptography. During Week 1, the Linux development environment was prepared for two foundational components: a C-based cryptographic engine using Open Quantum Safe (`liboqs`) and a userspace virtual filesystem interface built with Rust and FUSE.

## 2. Work completed

### 2.1 Post-quantum cryptography setup (C and liboqs)

The initial work focused on setting up and compiling the Open Quantum Safe (`liboqs`) library. A basic C program was developed to understand post-quantum cryptographic operations.

The program was designed to generate a CRYSTALS-Kyber public and private key pair and to perform basic encryption and decryption operations on a short message to explore the library's functionality.

### 2.2 Rust and FUSE filesystem setup

The second part involved setting up a Rust development environment and creating the initial project structure for filesystem integration.

A basic FUSE (Filesystem in Userspace) interface was implemented to understand how a virtual filesystem works. The application was designed to mount a virtual directory and return the message `Hello World` when the diagnostic file was accessed and read.

## 3. Technologies used

- C programming language
- Rust programming language
- Open Quantum Safe (`liboqs`)
- CRYSTALS-Kyber / ML-KEM exploration
- FUSE (Filesystem in Userspace)
- Linux operating system

## 4. Learning outcomes

- Understood the fundamentals of post-quantum cryptography.
- Learned the purpose and basic usage of the `liboqs` library.
- Understood public-key and secret-key generation.
- Explored basic cryptographic operations.
- Learned the fundamentals of Rust project development.
- Understood how FUSE enables the creation of virtual filesystems.
- Gained practical knowledge of mounting and accessing a virtual directory.

## 5. Conclusion

Week 1 established the foundation for QuantumVault. The cryptographic component introduced post-quantum key operations using C and `liboqs`, while the filesystem component introduced virtual directory creation using Rust and FUSE. These components provided the basis for the integration work in Week 2.

---

# Week 2 — Implementation report

## 1. Introduction

During Week 2, the standalone cryptographic engine and virtual filesystem developed in Week 1 were integrated into a single prototype. The main objective was to build a Rust-to-C Foreign Function Interface (FFI) bridge and connect the C processing routine to Linux FUSE file-creation and write callbacks.

## 2. Work completed

### 2.1 C shared library and Rust FFI bridge

- Refactored the post-quantum logic into `src/pqc_engine.h` and `src/pqc_engine.c`.
- Compiled the C implementation into the position-independent shared library `build/libpqc_engine.so`.
- Implemented the Rust FFI integration in `src/quantumvault_fuse/src/ffi.rs` and `build.rs`.
- Added Rust declarations/wrappers for calling the C functions used for key generation, payload processing, and C buffer cleanup.

### 2.2 FUSE write-path integration

- Configured `QuantumVaultFS` for read/write mounting with `MountOption::RW`.
- Added key-directory and backing-storage-directory creation during application startup.
- Added ML-KEM-768 keypair generation when the public-key file is not already present.
- Connected the FUSE `create()` and `write()` callbacks to the Rust-to-C processing path.
- Configured the write path to store the returned binary output in `vault_storage/<filename>.qvault`.

### 2.3 Verification performed

- Built the C shared library with GCC.
- Built the Rust FUSE application with Cargo.
- Mounted the filesystem at `/tmp/qvault_mount`.
- Confirmed the mount using `mountpoint`.
- Read the built-in `hello.txt` diagnostic file.
- Wrote a sample file through the mounted directory.
- Confirmed that the corresponding `.qvault` backing file was created.
- Inspected the backing file using `xxd` and checked whether the exact original sample string was present.
- Corrected the local key-directory and secret-key permissions and checked that `vault_keys/` was ignored by Git.

## 3. Current status and next steps

The Week 2 implementation demonstrates the integration of the Rust FUSE write path with the C processing routine through FFI. The current data transformation remains experimental and is not a secure authenticated-encryption design. Transparent decryption on read, robust multi-write handling, persistent metadata, and improved key management remain future work.

---

# Day 2: Implement ML-KEM-768 Decapsulation

## 1. Objective

The objective of Day 2 was to implement ML-KEM-768 decapsulation in the QuantumVault C cryptographic engine. This allows the receiver to recover the shared secret using their secret key and the KEM ciphertext generated by the sender.

## 2. Implementation Details

### A. Added Decapsulation Function

Implemented a new function:

`qv_decapsulate_shared_secret()`

This function accepts:
- ML-KEM ciphertext.
- Ciphertext length.
- Receiver's secret key file path.
- Output buffer for the recovered shared secret.
- Expected shared-secret length.

### B. Secret Key Loading

Implemented functionality to:
- Load the receiver's secret key from the specified file.
- Validate the secret key file length.
- Reject missing, incomplete, or oversized key files.
- Securely clear the secret-key memory after processing.

### C. ML-KEM-768 Decapsulation

Integrated the liboqs API:

`OQS_KEM_decaps()`

The function uses the receiver's secret key and the sender's KEM ciphertext to recover the shared secret.

### D. Header Updates

Updated `src/pqc_engine.h` with the new function declaration so that other project components and tests can access the decapsulation functionality.

### E. Dedicated Test Implementation

Created:

`tests/test_decapsulation.c`

The test performs the following operations:

1. Generates an ML-KEM-768 keypair using the QuantumVault engine.
2. Reads the generated public key.
3. Generates a sender shared secret and KEM ciphertext through encapsulation.
4. Calls the new QuantumVault decapsulation function.
5. Compares the sender's and receiver's shared secrets.

### F. Makefile Integration

Added the `test-decapsulation` target to the Makefile to simplify compilation and execution of the new test.

## 3. Files Modified or Created

| File | Changes |
|---|---|
| `src/pqc_engine.c` | Implemented ML-KEM-768 decapsulation |
| `src/pqc_engine.h` | Added decapsulation function declaration |
| `tests/test_decapsulation.c` | Created dedicated decapsulation test |
| `Makefile` | Added test-decapsulation target |

## 4. Testing and Validation

### Test 1: Build the project

Command:

`make`

Result: Successful compilation of the C cryptographic engine and Rust FUSE application.

### Test 2: Compile the decapsulation test manually

Command:

`gcc -O2 -Wall -Wextra tests/test_decapsulation.c -o build/test_decapsulation -Lbuild -lpqc_engine -loqs -Wl,-rpath,'$ORIGIN'`

Result: Test executable generated successfully.

### Test 3: Execute the decapsulation test

Command:

`./build/test_decapsulation`

Result:

- Keypair generation successful.
- Sender encapsulation successful.
- QuantumVault decapsulation successful.
- Sender and receiver shared secrets matched.

### Test 4: Run the integrated test target

Command:

`make test-decapsulation`

Result: Passed.

### Test 5: Existing ML-KEM verification

Command:

`make test-mlkem`

Result: Encapsulation and decapsulation verified. Both shared secrets matched.

### Test 6: Ciphertext tampering verification

Command:

`make test-tamper`

Result: Passed. The modified KEM ciphertext resulted in a different recovered shared secret, demonstrating ML-KEM implicit rejection behavior.

### Test 7: Final build verification

Command:

`make`

Result: Successful build.

### Test 8: Git whitespace validation

Command:

`git diff --check`

Result: No whitespace errors reported.

## 5. Outcome

Successfully implemented and tested ML-KEM-768 decapsulation in the QuantumVault C cryptographic engine.

The new implementation enables the receiver to recover the same shared secret generated by the sender during encapsulation.

The dedicated test and existing regression tests passed.

## 6. Next-Day Plan

Day 3: Integrate AES-256-GCM authenticated encryption.

Planned activities:
- Integrate an AES-256-GCM implementation.
- Use the ML-KEM shared secret as key material through an appropriate key-derivation function.
- Implement nonce generation.
- Add authentication tag generation and verification.
- Test encryption, decryption, and tampering detection.

**Security note:** QuantumVault's current file payload still uses experimental XOR processing. ML-KEM decapsulation is implemented, but secure authenticated file encryption is not yet complete.

# QuantumVault – Day 3: AES-256-GCM Authenticated Encryption

## 1. Overview

Day 3 focuses on implementing authenticated encryption in the QuantumVault Post-Quantum Secure File Storage System.

The implementation upgrades the QuantumVault container format to Version 2 and integrates:

- **ML-KEM-768** for post-quantum key encapsulation.
- **HKDF-SHA-256** for secure AES key derivation.
- **AES-256-GCM** for authenticated encryption and decryption.
- **OpenSSL 3.x** for cryptographic operations.
- **liboqs** for ML-KEM-768 implementation.

This hybrid encryption approach combines post-quantum key establishment with authenticated symmetric encryption.

## 2. Day 3 Objectives

1. Implement AES-256-GCM encryption.
2. Derive AES encryption keys using HKDF-SHA-256.
3. Generate secure random salts and nonces.
4. Implement authenticated decryption.
5. Detect ciphertext and authentication-tag tampering.
6. Upgrade the container format from Version 1 to Version 2.
7. Test encryption, decryption, and container integrity.

## 3. Cryptographic Architecture

QuantumVault uses the following encryption workflow:

**Encryption:**

1. Generate an ML-KEM-768 encapsulation using the recipient's public key.
2. Generate a random 32-byte HKDF salt.
3. Generate a random 12-byte AES-GCM nonce.
4. Derive a 256-bit AES key using HKDF-SHA-256.
5. Encrypt the plaintext using AES-256-GCM.
6. Generate a 16-byte authentication tag.
7. Store all required components in the Version 2 container.

**Decryption:**

1. Validate the container header and section lengths.
2. Extract the ML-KEM ciphertext, salt, nonce, encrypted payload, and authentication tag.
3. Decapsulate the ML-KEM ciphertext using the recipient's secret key.
4. Derive the AES-256 key using HKDF-SHA-256.
5. Authenticate and decrypt using AES-256-GCM.
6. Return plaintext only after successful authentication.

## 4. Version 2 Container Format

The new container structure is:

```text
+----------------------------------+
| Header                 32 bytes  |
+----------------------------------+
| ML-KEM-768 Ciphertext 1088 bytes |
+----------------------------------+
| HKDF Salt              32 bytes  |
+----------------------------------+
| AES-GCM Nonce          12 bytes  |
+----------------------------------+
| Encrypted Payload    Variable    |
+----------------------------------+
| Authentication Tag    16 bytes   |
+----------------------------------+
```

The header, KEM ciphertext, salt, and nonce are authenticated as Additional Authenticated Data (AAD).

**Total container size:**

32 + 1088 + 32 + 12 + Payload Length + 16 bytes.

## 5. Implementation Files

| File | Description |
|---|---|
| `Makefile` | Build configuration and test targets |
| `src/pqc_engine.c` | ML-KEM, HKDF, AES-GCM encryption and decryption implementation |
| `src/pqc_engine.h` | Public API and Version 2 container definitions |
| `tests/test_container.c` | Version 2 container structure validation |
| `tests/test_gcm.c` | AES-GCM encryption, decryption, and tampering tests |

The decryption function is exposed through the C API as `qv_decrypt_buffer()`.

## 6. Testing and Verification

The following tests were executed:

### Test 1: ML-KEM-768 Verification
- Generated an ML-KEM-768 keypair.
- Encapsulated a shared secret.
- Decapsulated the shared secret.
- Verified that both shared secrets matched.

**Result: PASS**

### Test 2: ML-KEM Ciphertext Tampering
- Modified the KEM ciphertext.
- Performed decapsulation.
- Verified implicit rejection behaviour through the changed shared secret.

**Result: PASS**

### Test 3: AES-256-GCM Encryption and Decryption
- Generated an ML-KEM keypair.
- Encrypted a plaintext message.
- Decrypted the generated container.
- Compared the decrypted plaintext with the original.

**Result: PASS**

### Test 4: Ciphertext Tampering
- Modified an encrypted payload byte.
- Attempted decryption.
- Verified that authentication failed.

**Result: PASS**

### Test 5: Authentication Tag Tampering
- Modified the GCM authentication tag.
- Attempted decryption.
- Verified that authentication failed.

**Result: PASS**

### Test 6: Container Structure Validation
- Verified the 32-byte header.
- Verified the KEM ciphertext length.
- Verified nonce and tag lengths.
- Verified total container size and section boundaries.

**Result: PASS**

### Test 7: Rust FUSE Build
- Executed the Cargo build.
- Verified successful compilation of the Rust FUSE project.

**Result: PASS**

## 7. Build and Execution

Build the C cryptographic library:

```bash
make build/libpqc_engine.so
```

Run the AES-GCM tests:

```bash
make test-gcm
```

Run ML-KEM verification:

```bash
make test-mlkem
```

Run the ML-KEM tampering test:

```bash
make test-tamper
```

Run the decapsulation test:

```bash
make test-decapsulation
```

Build the Rust FUSE project:

```bash
make all
```

Run the container test:

```bash
./build/test_container
```

## 8. Security Considerations

- AES-256-GCM provides confidentiality and authentication.
- A fresh random nonce must be used for every encryption operation under a given AES key.
- HKDF-SHA-256 derives the symmetric encryption key from the ML-KEM shared secret.
- Modified ciphertext or authentication tags must cause decryption failure.
- Secret keys must be stored securely.
- Unauthenticated plaintext must never be returned to the application.

Further security review and integration testing are required before production deployment.

## 9. Current Limitations and Future Work

- Integrate the decryption API into the Rust FUSE interface.
- Implement complete encrypted file read and write workflows.
- Improve error handling and secure memory management.
- Perform additional malformed-container and negative testing.
- Conduct security audits and performance evaluation.

## 10. Day 3 Conclusion

Day 3 successfully introduced AES-256-GCM authenticated encryption into QuantumVault.

The system now supports a hybrid post-quantum encryption pipeline using ML-KEM-768, HKDF-SHA-256, and AES-256-GCM.

The Version 2 container format provides authenticated encryption, and the implemented tests verified successful encryption and decryption, as well as rejection of modified ciphertext and authentication tags.

**Git commit:** `7242dbe`

**Commit message:** Day 3: Add AES-256-GCM authenticated encryption

## Repository

[QuantumVault — GitHub repository](https://github.com/vtu23484-cmd/2nd-Months-Cyber-Security-Project-Progress-Report-Weeks-1-4-Batch-22)

# QuantumVault – Daily Implementation Report
## Date: 16 December 2026

### 1. Today's Implementation

Today's development focused on implementing and testing **ML-DSA-65 (Module-Lattice-Based Digital Signature Algorithm)** for the QuantumVault Post-Quantum Secure File Storage System.

ML-DSA-65 is the standardized successor to CRYSTALS-Dilithium-3 and provides digital signatures for authentication and integrity verification.

### 2. Files Implemented or Modified

| File | Implementation |
|---|---|
| `src/pqc_engine.c` | Implemented ML-DSA-65 key generation, digital signing and signature verification. |
| `src/pqc_engine.h` | Added function declarations for signature key generation, signing and verification. |
| `tests/test_signature.c` | Created a dedicated test program for signature generation, verification and tampering detection. |

### 3. Functions Implemented

The following C functions were added:

- `qv_generate_signature_keypair()` – Generates an ML-DSA-65 public and private key pair.
- `qv_sign_buffer()` – Generates a digital signature for input data.
- `qv_verify_buffer()` – Verifies a digital signature against the original message.

### 4. ML-DSA-65 Cryptographic Parameters

| Parameter | Size |
|---|---:|
| Public key | 1,952 bytes |
| Secret key | 4,032 bytes |
| Digital signature | 3,309 bytes |

Implementation uses the `liboqs` library (version 0.18.0-dev).

### 5. Testing and Verification

The following tests were successfully executed:

1. ML-DSA-65 key pair generation.
2. Digital signature generation.
3. Verification of the original message.
4. Rejection of a modified message.
5. Rejection of a modified digital signature.

**Test result: ALL ML-DSA-65 SIGNATURE TESTS PASSED!**

The test confirmed that valid messages are accepted and modified messages or signatures are rejected.

### 6. Build and Test Commands

Compile the cryptographic library:

```bash
make build/libpqc_engine.so
```

Compile the signature test:

```bash
gcc -O2 -Wall -Wextra -I src tests/test_signature.c \
    -Lbuild -lpqc_engine -loqs -lcrypto \
    -Wl,-rpath,'$ORIGIN' \
    -o build/test_signature
```

Run the test:

```bash
./build/test_signature
```

### 7. Security Considerations

- ML-DSA-65 uses separate public and secret signing keys.
- Secret signing keys must be protected with restrictive file permissions.
- Signature verification must succeed before accepting signed data as authentic.
- The signing and verification functions are currently tested independently.
- Integration with encrypted QVAULT2 containers and the Rust FUSE filesystem remains future work.

### 8. Current Project Progress

| Component | Status |
|---|---|
| ML-KEM-768 key encapsulation | Implemented |
| HKDF-SHA256 key derivation | Implemented |
| AES-256-GCM encryption/decryption | Implemented |
| QVAULT2 container format | Implemented |
| Rust/C FFI integration | Basic integration implemented |
| FUSE transparent encryption/decryption | Tested |
| ML-DSA-65 key generation | Implemented and tested |
| ML-DSA-65 digital signing | Implemented and tested |
| ML-DSA-65 signature verification | Implemented and tested |
| Signature integration into FUSE | Pending |

### 9. Next Development Plan – 17 December 2026

The next implementation stage will integrate ML-DSA-65 digital signatures into the existing encrypted file storage workflow.

Planned activities:

1. Sign complete encrypted QVAULT2 containers.
2. Verify container signatures before decryption.
3. Integrate signature functions through Rust/C FFI.
4. Update FUSE read and write operations.
5. Test modified and corrupted encrypted containers.
6. Add integrated signature test targets to the Makefile.

### 10. Conclusion

On 16 December 2026, ML-DSA-65 digital signature functionality was successfully implemented and independently tested in QuantumVault.

The implementation establishes the foundation for authenticated encrypted file storage. The next stage will combine post-quantum encryption and digital signatures into the existing FUSE-based storage system.

**Project:** QuantumVault – Post-Quantum Secure File Storage System  
**Implementation Date:** 16 December 2026  
**Status:** ML-DSA-65 standalone implementation and tests completed.
# QuantumVault – Day 6: Security Hardening and Integration Testing

## 1. Overview

Today's development focused on improving the security and reliability of the QuantumVault post-quantum secure file storage system. The main activities included private-key permission hardening, ML-DSA-65 digital signature verification, FUSE integration testing, and encrypted-container tamper detection.

## 2. Private-Key Permission Hardening

Improved the protection of cryptographic private keys by restricting file permissions.

| Key file | Permission |
|---|---|
| `public.key` | 644 |
| `secret.key` | 600 |
| `sign_public.key` | 644 |
| `sign_secret.key` | 600 |

Private keys are restricted to owner-only access to reduce the risk of unauthorized access.

## 3. ML-DSA-65 Digital Signature Verification

Validated the digital signature verification process using ML-DSA-65.

The system verifies the signature of the encrypted container before allowing decryption. This helps detect unauthorized modifications to stored encrypted data.

The verification process was integrated between the Rust FUSE layer and the C cryptographic engine through FFI.

## 4. Signed Container Format

Implemented and tested the signed-container structure:

- `QVSIG001` – signed-container identifier.
- Signature length – stored as a 4-byte big-endian integer.
- ML-DSA-65 signature – protects the encrypted container's integrity and authenticity.
- QVAULT2 container – contains the encrypted file data.
## 5. FUSE Integration Testing

Tested the QuantumVault filesystem by creating and reading a file through the mounted FUSE directory.

Mount point:

`/tmp/qvault_mount`

Backing storage:

`vault_storage/`

The test confirmed that plaintext written through the mounted filesystem could be stored in encrypted form and successfully recovered during a read operation.

## 6. Signature Tampering Test

Performed a controlled tampering test on a signed encrypted container.

- Created a backup of the original encrypted container.
- Modified a byte in the digital signature.
- Attempted to read the corresponding file through FUSE.
- The read operation failed with an Input/Output error (`EIO`), indicating that signature verification rejected the modified container.
- Restored the original container from the backup.
- Compared SHA-256 hashes to confirm that the restored file matched the original.
- Successfully read the original plaintext after restoration.

## 7. Cryptographic Testing

The following tests were completed successfully:

- ML-KEM-768 key generation and encapsulation/decapsulation.
- Shared-secret agreement between sender and receiver.
- HKDF-SHA256 key derivation.
- AES-256-GCM encryption and decryption.
- AES-GCM ciphertext and authentication-tag tampering rejection.
- ML-DSA-65 signature generation and verification.
- Modified encrypted-container and signature rejection.

## 8. Build Verification

Verified the project build using:

```bash
make
cargo check
```

Both completed successfully.

## 9. Day 6 Outcome

Today's work strengthened QuantumVault's key-file permissions, digital signature verification, and FUSE integration. Controlled tampering tests demonstrated that modified signed containers are rejected before decryption.


# Week 4 Progress – QuantumVault
## Day 6: Security Hardening and Final Integration Testing

### 1. Work Overview

Today's development focused on strengthening the security of QuantumVault and validating the integration between the C-based post-quantum cryptographic engine and the Rust-based FUSE filesystem.

The main focus was private-key access restrictions, ML-DSA-65 signature verification, signed-container validation, and tamper-detection testing.

### 2. Security Improvements

- Applied restrictive file permissions to cryptographic private keys.
- Set ML-KEM and ML-DSA private-key files to permission `600`.
- Kept public-key files at permission `644`.
- Reviewed the Rust-to-C FFI integration for digital signature verification.
- Ensured that signed encrypted containers are verified before decryption.

### 3. Signed Container Validation

Validated the `QVSIG001` signed-container format, which includes:

- Signed-container magic identifier.
- Four-byte big-endian signature length.
- ML-DSA-65 digital signature.
- Original QVAULT2 encrypted container.

The Rust FUSE layer extracts the signature and encrypted data before passing them to the C verification function.

### 4. Cryptographic Testing

Completed the following validation tests:

- ML-KEM-768 key generation.
- Key encapsulation and decapsulation.
- Shared-secret agreement.
- HKDF-SHA256 key derivation.
- AES-256-GCM encryption and decryption.
- AES-GCM ciphertext and authentication-tag tampering rejection.
- ML-DSA-65 signature verification.
- Signed-container and signature tampering detection.

### 5. FUSE Integration Testing

Performed file creation, encrypted storage, and plaintext recovery tests through the mounted QuantumVault filesystem.

Test mount point:

`/tmp/qvault_mount`

Encrypted backing storage:

`vault_storage/`

Successfully confirmed that a file written through the FUSE mount could be read back with its original plaintext content.

### 6. Digital Signature Tampering Experiment

Conducted a controlled test to verify the system's response to modified signatures.

1. Created a backup of the original signed encrypted container.
2. Modified a byte in the stored signature.
3. Attempted to read the file through the FUSE mount.
4. The read operation returned an Input/Output error (`EIO`).
5. Restored the original encrypted container.
6. Compared SHA-256 hashes to confirm successful restoration.
7. Verified that the original plaintext could be read again.

**Result:** The modified signature was rejected, and normal file access was restored after replacing the original container.

### 7. Build and Compilation Verification

Verified the project using:

```bash
make
cargo check
```

Both build and compilation checks completed successfully.

### 8. Week 4 Progress Summary

The current development phase has achieved the following:

- Cryptographic operations integrated into QuantumVault.
- ML-DSA-65 digital signature verification integrated with FUSE.
- Private-key file permissions restricted.
- Signed-container verification performed before decryption.
- Cryptographic tampering tests completed.
- FUSE encrypted file read/write integration validated.
- Final build and compilation checks passed.

### 9. Next Steps

- Perform additional security and edge-case testing.
- Improve error handling and recovery mechanisms.
- Review secure key creation and storage practices.
- Conduct further testing before considering production deployment.

**Overall Status:** Week 4 core implementation and planned integration testing completed. Additional security auditing and production hardening remain.
The planned core implementation and integration tests for this development phase are complete. Further security auditing, error-handling improvements, and production hardening remain future work.


# Week 4 Progress – Day 7
## Error Handling and Input Validation

### 1. Work Overview

Focused on improving QuantumVault's error handling and validating input data across the cryptographic engine and Rust FUSE integration.

### 2. Development Activities

- Reviewed input validation in the C cryptographic functions.
- Checked handling of invalid and incomplete encrypted containers.
- Reviewed signed-container header and signature-length validation.
- Examined error propagation between C functions and Rust FFI.
- Checked how FUSE handles failed signature verification and decryption operations.

### 3. Security Validation

Focused on preventing malformed input from causing unexpected behavior.

Test cases to validate:

- Invalid container magic values.
- Truncated encrypted containers.
- Missing or empty signatures.
- Invalid signature lengths.
- Incorrect key-file lengths.

### 4. Expected Outcome

Improve the reliability of QuantumVault when processing invalid or corrupted encrypted data.


# QuantumVault – Week 4 Progress
## Day 7: Error Handling and Input Validation

### 1. Overview

Today's work focused on reviewing and strengthening error handling and input validation in QuantumVault. The objective was to ensure that malformed, incomplete, or corrupted encrypted data is handled safely by the cryptographic engine and Rust-based FUSE filesystem.

### 2. Input Validation

Reviewed validation mechanisms for the following components:

- QVAULT2 encrypted-container header.
- QVSIG001 signed-container identifier.
- Signature length and container boundaries.
- Cryptographic key-file sizes.
- Empty or incomplete input buffers.

### 3. Signed Container Validation

Reviewed the signed-container parsing process to ensure that:

- Invalid magic identifiers are rejected.
- Incomplete headers are rejected.
- Invalid signature lengths are detected.
- Integer overflow is prevented during container-length calculations.
- Empty encrypted-container data is rejected.

### 4. Error Handling in C and Rust Integration

Reviewed error propagation between the C cryptographic engine and Rust FUSE implementation.

The verification process ensures that a failed ML-DSA-65 signature check prevents the encrypted container from proceeding to decryption.

FUSE reports an Input/Output error (`EIO`) when signed-container verification fails.

### 5. Security Testing Areas

Reviewed the following negative test scenarios:

- Modified container headers.
- Truncated encrypted containers.
- Invalid or missing signatures.
- Incorrect signature lengths.
- Invalid cryptographic key files.

### 6. Development Outcome

This work focused on reviewing existing validation mechanisms and identifying areas requiring additional negative testing.

The objective is to improve QuantumVault's reliability when handling corrupted or unexpected encrypted data.

### 7. Next Steps

- Expand automated malformed-input tests.
- Review memory handling and cleanup.
- Improve error reporting.
- Continue key-management security reviews.

### 8. Progress Summary

Today's work concentrated on error handling, signed-container validation, and secure failure handling across the C cryptographic engine and Rust FUSE layer.
# QuantumVault – Week 4 Progress
## Day 8: Cryptographic Key Management and Secure Storage

### 1. Overview

Today's work focused on reviewing cryptographic key management and improving the security of key storage in QuantumVault. The review covered ML-KEM-768 encryption keys, ML-DSA-65 signing keys, private-key permissions, and secure handling of sensitive cryptographic data.

### 2. Key Permission Review

Reviewed the permissions assigned to the cryptographic key files.

| Key File | Permission | Purpose |
|---|---|---|
| `public.key` | 644 | ML-KEM public key |
| `secret.key` | 600 | ML-KEM private key |
| `sign_public.key` | 644 | ML-DSA public key |
| `sign_secret.key` | 600 | ML-DSA private key |

Private-key files are restricted to owner-only access.

### 3. Key Generation and Loading Review

Reviewed the key-generation and key-loading functions in the C cryptographic engine.

- ML-KEM-768 key-pair generation.
- ML-DSA-65 signing key-pair generation.
- Public and private key file handling.
- Validation of key-file sizes during cryptographic operations.
- Error handling when key files cannot be opened or read correctly.

### 4. Sensitive Memory Handling

Reviewed the handling of sensitive cryptographic buffers.

- Secure cleanup of ML-KEM secret-key buffers.
- Secure cleanup of ML-DSA secret-key buffers.
- OpenSSL memory cleansing for AES key material.
- Reviewed cleanup behavior during encryption and decryption failures.

### 5. Git and Key Security

Reviewed the importance of preventing private-key exposure through version control.

- Avoid committing private-key files.
- Keep generated key material separate from source code.
- Review repository changes before staging files.
- Maintain restrictive permissions for secret-key files.

### 6. Security Review Outcome

Today's review focused on key-file permissions, key loading, and sensitive memory handling. These checks help reduce the risk of unauthorized access to cryptographic secrets.

### 7. Future Improvements

- Review secure key creation permissions.
- Improve key backup and recovery procedures.
- Perform additional memory-safety testing.
- Review key rotation and lifecycle management.
- Conduct further security auditing.

### 8. Progress Summary

Reviewed QuantumVault's ML-KEM-768 and ML-DSA-65 key-management implementation, private-key access permissions, and sensitive memory cleanup practices.
### 5. Next Steps
# Day 7 – QuantumVault Project Progress

## Work Completed

### 1. CLI Launcher Implementation
- Created the `scripts/quantumvault` launcher script.
- Added support for the following commands:
  - `quantumvault start`
  - `quantumvault stop`
  - `quantumvault status`
- Configured the launcher to build and start the QuantumVault application.
- Added the launcher to the user's local PATH using `~/.local/bin/quantumvault`.

### 2. Release Build and Application Startup
- Successfully built the Rust application in release mode.
- Integrated the existing C cryptographic shared library with the Rust application.
- Successfully started the QuantumVault FUSE application using the CLI launcher.
- Configured application logging and PID tracking.

### 3. Runtime Management
- Configured the vault mount point:
  `~/QuantumVault`
- Configured application logs:
  `~/.local/state/quantumvault/quantumvault.log`
- Configured PID and mount-point state tracking for application management.

## Next Steps

### Desktop GUI Development
The next phase is to develop a simple desktop GUI using Python and PySide6 while retaining the existing C cryptographic engine and Rust FUSE implementation.

Planned GUI features:
- Start and stop the vault.
- Select files for encryption and decryption.
- Display encrypted files.
- Verify digital signatures.
- Demonstrate tamper detection.
- Display vault and security status.

## Current Project Status

- C cryptographic engine: Implemented.
- Post-quantum cryptographic integration: Implemented.
- Rust FUSE application: Implemented.
- CLI launcher: Implemented.
- Release build and startup: Successfully tested.
- Desktop GUI: Pending.
- GUI integration and final demonstration testing: Pending.

**Next milestone:** Complete a basic reviewer-ready desktop GUI, targeting approximately 1–2 hours of focused development, subject to integration testing.

Continue testing file recovery, malformed containers, and cryptographic error handling.
## Disclaimer

