# QuantumVault — Post-Quantum Secure Storage

QuantumVault is a local encrypted file-storage prototype that combines post-quantum cryptography, authenticated encryption, digital signatures, a FUSE-based filesystem, and a web-based management interface.

The project is designed to explore how post-quantum cryptographic algorithms can be integrated into a practical file-storage workflow.

---

## Project Overview

QuantumVault brings together:

- **ML-KEM-768** for post-quantum key encapsulation.
- **HKDF-SHA-256** for deriving encryption keys.
- **AES-256-GCM** for authenticated data encryption.
- **ML-DSA-65** for post-quantum digital signatures.
- **FUSE** for filesystem integration.
- **C and Rust FFI** for cryptographic and filesystem integration.
- **Python backend** for application and API operations.
- **HTML, CSS, and JavaScript frontend** for the web interface.

The application supports local vault management, user authentication, encrypted file operations, signature verification, and GUI-based vault unlocking.

## Current Project Features

### Cryptographic Protection

- Post-quantum key encapsulation using ML-KEM-768.
- AES-256-GCM authenticated encryption.
- HKDF-SHA-256 key derivation.
- ML-DSA-65 digital signatures.
- Signature verification during file verification operations.
- Secure handling of sensitive key material in the cryptographic and FUSE components.

### Vault and Filesystem

- Encrypted file storage.
- FUSE-based filesystem integration.
- Vault initialization and unlocking.
- Master-password-based vault access.
- Encrypted data stored separately from key material.
- CLI-based application lifecycle management.

### Web Application

- Web-based QuantumVault dashboard.
- User signup and login.
- Overview and security sections.
- My Files interface.
- Account page.
- Security Center and Activity navigation.
- GUI-based master-password entry.
- Master-password confirmation during initial vault setup.
- GUI-based vault unlock.
- Existing account, sharing, and two-factor authentication workflows.

---

# System Architecture

The project uses multiple components working together.

| Component | Responsibility |
|---|---|
| C cryptographic engine | Cryptographic operations using liboqs and AES-GCM |
| Rust FUSE application | Vault unlocking and filesystem integration |
| C/Rust FFI | Connects Rust application code to the C cryptographic engine |
| Python backend | HTTP API, authentication, vault lifecycle, and application logic |
| Web frontend | User interface and dashboard |
| CLI launcher | Starts, stops, and checks the application |

## Cryptographic Workflow

1. The vault is initialized and its cryptographic keys are generated.
2. ML-KEM-768 is used as the post-quantum key encapsulation mechanism.
3. HKDF-SHA-256 derives the required encryption key material.
4. AES-256-GCM encrypts and authenticates file data.
5. ML-DSA-65 provides digital signatures and signature verification.
6. The FUSE layer provides filesystem access to the vault.
7. The backend and frontend provide the user-facing management workflow.

---

# Project Directory Layout

The current application uses the following main directories:

```text
quantumvault/
│
├── build/
│   └── qvault-cli
│
├── scripts/
│   └── quantumvault
│
├── src/
│   └── quantumvault_fuse/
│       ├── src/
│       │   └── main.rs
│       └── target/
│
├── webapp/
│   ├── index.html
│   └── server.py
│
├── vault_data/
│   ├── keys/
│   ├── store/
│   └── fuse.log
│
├── Makefile
└── README.md
```

The exact contents of build and source directories may change as development continues.

## Important Storage Locations

| Location | Purpose |
|---|---|
| `vault_data/keys/` | Vault cryptographic key material |
| `vault_data/store/` | Encrypted vault data |
| `vault_data/fuse.log` | FUSE-related log output |
| `/tmp/qvault_mount_<uid>` | Runtime FUSE mount location |
| `webapp/` | Backend and frontend application |

**Important:** Do not manually delete or replace existing vault keys or encrypted storage while using an initialized vault.

---

# Installation and Configuration

## Prerequisites

The development environment requires:

- Linux
- GCC or a compatible C compiler
- Make
- Rust and Cargo
- Python 3
- FUSE support
- liboqs
- OpenSSL development libraries, where required by the build configuration

The required dependencies must be installed and configured before building the project.

## Build the Project

From the project root:

```bash
cd ~/quantumvault
make
```

This builds the required application components according to the project Makefile.

Do not remove existing key files or encrypted storage when rebuilding the application.

---

# Running QuantumVault

QuantumVault uses a CLI launcher for application lifecycle management.

The CLI is used to start, stop, and check the application. The master password is entered through the web interface.

## Start

```bash
./scripts/quantumvault start
```

## Check Status

```bash
./scripts/quantumvault status
```

## Stop

```bash
./scripts/quantumvault stop
```

## Open the Web Interface

After starting the application, open:

```text
http://127.0.0.1:8080
```

The backend listens on the local loopback interface by default.

---

# Master Password and Vault Unlocking

The current application workflow is designed to keep master-password entry in the GUI rather than requiring the user to enter it in the terminal.

### First-Time Initialization

1. Start QuantumVault using the CLI launcher.
2. Open the web interface.
3. Enter a master password in the GUI.
4. Confirm the master password.
5. The backend initializes the vault if the required key material does not already exist.
6. The backend passes the password to the Rust FUSE process through standard input.
7. The FUSE component unlocks the vault and mounts the filesystem.

### Subsequent Unlocks

1. Start the application.
2. Open the web interface.
3. Enter the existing master password.
4. The backend passes it to the FUSE process.
5. The vault is unlocked if authentication succeeds.

The Rust FUSE component reads the password from standard input and clears its temporary password buffer after use.

**Important:** The master password is not intended to be supplied as a command-line argument.

---

# Four-Week Development Progress

This section records the development milestones from the initial implementation through the current application.

## Week 1 — Project Foundation and Initial Cryptographic Design

### Objectives

- Establish the QuantumVault project structure.
- Understand the post-quantum cryptography workflow.
- Set up the C-based cryptographic engine.
- Integrate the initial liboqs functionality.
- Begin implementing ML-KEM-768 key generation and encapsulation.
- Establish the initial encrypted-storage workflow.

### Development Work

- Created the initial project source structure.
- Configured the cryptographic development environment.
- Integrated the liboqs library.
- Implemented the initial ML-KEM-768 key-generation workflow.
- Worked on public-key and secret-key storage.
- Developed the initial encryption and decryption interfaces.
- Started defining the encrypted file-container format.

### Outcome

The first week established the project's cryptographic foundation and initial storage design.

## Week 2 — Authenticated Encryption and Key Derivation

### Objectives

- Improve the encryption workflow.
- Move beyond the initial experimental payload-protection approach.
- Introduce authenticated encryption.
- Establish a consistent key-derivation workflow.

### Development Work

- Integrated AES-256-GCM for authenticated encryption.
- Implemented encryption and decryption operations.
- Integrated HKDF-SHA-256 for deriving encryption keys.
- Connected ML-KEM-768 shared-secret generation to the encryption workflow.
- Worked on encrypted-container structure and metadata.
- Added error handling and memory-cleanup improvements.
- Tested encryption and decryption operations.

### Outcome

The project moved toward an authenticated-encryption design using post-quantum key encapsulation and derived symmetric encryption keys.

## Week 3 — Filesystem Integration and Digital Signatures

### Objectives

- Integrate encrypted storage with a filesystem interface.
- Develop the Rust FUSE component.
- Add post-quantum digital signatures.
- Connect cryptographic operations with filesystem operations.

### Development Work

- Developed the Rust FUSE application.
- Integrated Rust and C through FFI.
- Connected vault key operations to the filesystem layer.
- Implemented ML-DSA-65 signature generation.
- Implemented digital signature verification.
- Worked on signed file containers.
- Integrated encrypted file access through the FUSE layer.
- Tested file storage and retrieval workflows.
- Investigated file corruption and signature-verification behaviour.

### Outcome

The project developed beyond standalone cryptographic functions into a filesystem-based encrypted-storage application with digital-signature support.

## Week 4 — Security Improvements, CLI Management, and Application Integration

### Objectives

- Improve key handling and vault operations.
- Strengthen filesystem integration.
- Implement application lifecycle management.
- Integrate the web interface and backend.
- Improve the overall user workflow.

### Development Work

- Improved key-management and vault-unlocking logic.
- Worked on secure handling of sensitive key material.
- Integrated signature verification into file operations.
- Continued testing encrypted file access and recovery behaviour.
- Developed the CLI launcher for application start, stop, and status operations.
- Integrated the Python backend with the FUSE process.
- Developed the web-based management interface.
- Added user authentication and account workflows.
- Integrated existing sharing and two-factor authentication workflows.
- Added dashboard navigation for Overview, My Files, Security Center, Activity, and Account.

### Outcome

The project evolved into an integrated local application combining cryptographic operations, filesystem access, backend APIs, CLI lifecycle management, and a web-based user interface.

---

# Latest Development Updates — 24 December 2026

This section records the latest application-integration work.

## 1. GUI-Based Master Password

The master-password workflow was moved toward the web interface.

- The application is started through the CLI.
- The user enters the master password through the GUI.
- First-time initialization includes password confirmation.
- Subsequent unlocks use the existing master password.
- The backend handles the vault initialization and unlock process.

## 2. Backend Vault Management

The Python backend was updated to support separate vault status and unlock operations.

The following API operations are included:

| API operation | Purpose |
|---|---|
| `status` | Checks whether the vault is initialized and unlocked |
| `unlock` | Starts the vault-unlocking workflow |
| `signup` | User registration |
| `login` | User authentication |

The backend also checks vault state before allowing protected operations.

## 3. Rust FUSE Password Handoff

The Rust FUSE component receives the master password through standard input.

The backend starts the FUSE process and supplies the password through a pipe.

The Rust component:

- Reads the password from standard input.
- Uses it to unlock the existing vault keys.
- Clears the temporary password buffer.
- Proceeds with the filesystem mount when unlocking succeeds.

The password is not intended to be passed as a command-line argument.

## 4. Password Handoff Correction

A newline-handling issue was identified in the backend password handoff.

The Python source was corrected so that the password is sent with an actual newline terminator, matching the input-reading behaviour of the Rust FUSE component.

The backend Python syntax check was completed successfully using:

```bash
python3 -m py_compile webapp/server.py
```

## 5. Frontend Navigation Improvements

The dashboard navigation was updated to include:

- Overview
- My Files
- Security Center
- Activity
- Account

The username control opens the Account page, and the Activity navigation directs the user to the relevant security-event section.

## 6. Current Runtime Validation

The backend was started and the status endpoint was checked.

The response confirmed that the vault was initialized but remained locked at that point.

The GUI-based unlock workflow still requires successful end-to-end runtime validation after the password handoff correction.

---

# Current Project Status

| Area | Development status |
|---|---|
| ML-KEM-768 integration | Implemented |
| HKDF-SHA-256 key derivation | Integrated |
| AES-256-GCM encryption | Integrated |
| ML-DSA-65 signatures | Integrated |
| Rust FUSE integration | Implemented |
| C/Rust FFI | Integrated |
| Python backend | Implemented |
| Web dashboard | Implemented |
| User authentication | Implemented |
| Sharing and 2FA workflows | Existing workflows retained |
| CLI start/stop/status | Implemented |
| GUI master-password entry | Integrated in source |
| GUI vault unlock | End-to-end validation pending |
| Complete application testing | Ongoing |

---

# Security Considerations and Limitations

QuantumVault is a local development prototype. It should not be treated as a fully audited production security product.

- The backend currently binds to `127.0.0.1`.
- The web interface uses local HTTP.
- The backend process and the machine administrator remain within the local trust boundary.
- The current design is not end-to-end encrypted against a compromised server operator.
- Cryptographic implementation and integration require further independent review.
- Password handling, error handling, key lifecycle, and recovery workflows require continued testing.
- A successful build or syntax check does not prove that every runtime security property works correctly.

Do not use this prototype as the sole protection for critical production data.

---

# Testing and Validation

The project should be validated through the following operations:

1. Build the application.
2. Start the application using the CLI launcher.
3. Check the backend status endpoint.
4. Initialize a new test vault where appropriate.
5. Unlock an existing test vault through the GUI.
6. Confirm that the FUSE mount is available.
7. Store a test file.
8. Confirm that the stored representation is encrypted.
9. Retrieve and verify the original file.
10. Test digital-signature verification.
11. Test incorrect-password handling.
12. Stop the application and verify that the FUSE mount is cleaned up.

Use test data for validation and preserve existing vault keys and encrypted files.

---

# Future Improvements

- Complete GUI unlock and initialization testing.
- Improve error reporting for failed vault unlocks.
- Improve application shutdown and FUSE cleanup.
- Add further automated encryption and decryption tests.
- Expand signature-verification tests.
- Improve key lifecycle and recovery handling.
- Perform security review of password handling and backend access controls.
- Add stronger deployment protections before considering production use.

---

# Conclusion

QuantumVault has progressed from an initial post-quantum cryptographic implementation into an integrated local encrypted-storage application.

Across the four development weeks, the project introduced ML-KEM-768, AES-256-GCM, HKDF-SHA-256, ML-DSA-65, Rust FUSE integration, C/Rust FFI, backend services, and a web-based management interface.

The latest development work focuses on simplifying application startup and making vault initialization and unlocking available through the GUI while retaining CLI-based application lifecycle management.

The next priority is to complete and validate the full startup, GUI unlock, filesystem mount, encrypted file access, and shutdown workflow.

---

**Project:** QuantumVault — Post-Quantum Secure Storage  
**Development period:** Four-week implementation and integration  
**Current phase:** Application integration and runtime validation  
**Platform:** Linux  
**Cryptographic foundation:** ML-KEM-768, HKDF-SHA-256, AES-256-GCM, ML-DSA-65
