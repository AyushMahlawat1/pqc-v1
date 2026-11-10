# Reproducibility Audit and Empirical Verification

**Project:** Fault Resilience Analysis of Post-Quantum Cryptographic Implementations for Space Systems  
**Evaluation Target:** Reproduction Viability of Historical Test Suites and Empirical Artifacts  
**Auditor:** Antigravity AI Engineering & Research Assistant (Pair Programming with Ayush)  
**Date of Audit:** November 10, 2026  
**Timestamped Reproduction Workspace:** [`reproduction_runs/run_20261110_213500/`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/reproduction_runs/run_20261110_213500/)

---

## 1. Executive Summary

This audit assesses the experimental reproducibility of the test runners in `pqc-research-astra-sec`, focusing on:
- `tfib_experiments/run_step2b_tests.sh`
- `tfib_experiments/run_step2b_mutation_checks.sh`
- `tfib_experiments/run_step2c_tests.sh`

### Key Audit Findings:
1. **Host Toolchain Divergence:** The repository's shell scripts were authored on macOS Darwin ARM64 using Apple Clang and macOS Homebrew (`/opt/homebrew/opt/liboqs`). On the current Windows host (MSYS2 GCC 13.2.0, Git Bash 5.2.26), executing these scripts unmodified fails immediately due to missing `/opt/homebrew/opt/liboqs`, missing `clang`, and reliance on Mach-O inspection tools (`otool -tV`).
2. **Critical Dataset Overwrite Hazard:** Both `run_step2c_tests.sh` (lines 59–62) and `phase18_audit/production_reproducer.c` (line 32) hardcode output paths that overwrite historical canonical datasets (`phase2_step2c_trial_results.csv` and `raw_production_trials.csv`). Under strict research rules, executing these commands directly in place is prohibited.
3. **Successful Isolated Reproductions:** By redirecting outputs into a fresh, isolated timestamped directory (`reproduction_runs/run_20261110_213500/`):
   - **NIST FIPS 203 & 204 KAT Verification:** 100% verified (6/6 algorithms pass).
   - **Cleanroom Production Reproducer:** 400/400 trials reproduced with exact fidelity (100 clean, 100 transient recoveries, 200 fail-stops, 0 SDC).
   - **Gate B Semantic Ledger Validator:** 11/11 tests pass.
   - **Evidence Manifest Integrity:** 29/29 registered artifacts match their authoritative SHA-256 digests.

---

## 2. Environment Comparison

Table 2.1 contrasts the authoring environment against the current audit environment:

### Table 2.1: Toolchain and Environment Inventory

| Parameter | Original Research Environment | Current Audit Host Environment | Impact on Reproduction |
|:---|:---|:---|:---|
| **Operating System** | macOS Darwin 25.1.0 / 27.0.0 | Windows 11 (NT 10.0.26100) | Posix paths vs Windows path delimiters |
| **C Compiler** | Apple Clang 17.0.0 / 21.0.0 | MSYS2 GCC 13.2.0 (`x86_64-w64-mingw32`) | `clang` command not recognized in cmd/ps1 |
| **Shell Environment** | zsh / GNU bash 3.2 | Git Bash 5.2.26(1)-release | Shell scripts executable via Git Bash |
| **Binary Disassembler** | `otool -tV` (macOS Mach-O) | `objdump` / `nm` (GNU Binutils) | `otool` fails on Windows/ELF/PE binaries |
| **External Cryptographic Dependency** | liboqs in `/opt/homebrew/opt/liboqs` | Not installed in host PATH | Oracle compilation fails without liboqs |
| **Make Utility** | GNU Make (Xcode CLI Tools) | GNU Make 4.4.1 (`mingw32-make`) | Makefiles require `CC=gcc` adjustments |

---

## 3. Prioritized Script-by-Script Audit

### 3.1 `run_step2b_tests.sh`

- **Script Path:** [`tfib_experiments/run_step2b_tests.sh`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/tfib_experiments/run_step2b_tests.sh)
- **Purpose:** Verifies deterministic PRF integration, builds `libindependent_oracle.a`, checks symbol tables for forbidden `rand`/`srand` calls, and verifies zero call-site references to `mlkem768_keypair`.
- **Execution Test Command:**
  ```bash
  "C:\Program Files\Git\bin\bash.exe" -c "./tfib_experiments/run_step2b_tests.sh"
  ```
- **Observed Result:**
  ```text
  Running Phase 2 Step 2B Build & Test Verification (Remediated)
  Working Directory: /c/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec
  ERROR: liboqs not found at /opt/homebrew/opt/liboqs.
  ```
- **Exit Code:** `1`
- **Root Cause Analysis:**
  1. Lines 18–22 check for the directory `/opt/homebrew/opt/liboqs`. Because this is a macOS Homebrew path, it does not exist on Windows or standard Linux installations.
  2. Line 25 invokes `make -C tfib_experiments/phase11_oracle all`, which invokes `clang` and includes `<oqs/oqs.h>`.
  3. Line 51 uses `otool -tV` to inspect binary disassembly, which is unavailable outside macOS.
- **Classification:** **UNREPRODUCIBLE OUT-OF-THE-BOX ON NON-MACOS PLATFORMS** (Requires liboqs portability wrapper and GNU `objdump` substitution).

---

### 3.2 `run_step2b_mutation_checks.sh`

- **Script Path:** [`tfib_experiments/run_step2b_mutation_checks.sh`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/tfib_experiments/run_step2b_mutation_checks.sh)
- **Purpose:** Verifies test-harness falsifiability by deliberately injecting 3 mutations:
  - Mutation 1: Corrupt expected valid secret in clean-path test.
  - Mutation 2: Force output to rejection key on clean ciphertext.
  - Mutation 3: Remove locus input differentiation from campaign PRF.
- **Execution Test Command:**
  ```bash
  "C:\Program Files\Git\bin\bash.exe" -c "./tfib_experiments/run_step2b_mutation_checks.sh"
  ```
- **Observed Result:**
  ```text
  Phase 2 Step 2B Rigorous Mutation Verification
  Working Directory: /c/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec
  [*] Baseline: Verifying unmutated test suite passes with exit code 0...
  ./tfib_experiments/run_step2b_mutation_checks.sh: line 31: clang: command not found
  ```
- **Exit Code:** `127` (Command not found)
- **Root Cause Analysis:**
  1. Line 19 defines `COMPILE_CMD="clang -O3 ... -I/opt/homebrew/opt/liboqs/include ... -L/opt/homebrew/opt/liboqs/lib -loqs"`.
  2. The shell cannot find `clang` executable in PATH.
- **Classification:** **UNREPRODUCIBLE OUT-OF-THE-BOX ON WINDOWS** (Requires compiler abstraction `CC=${CC:-gcc}`).

---

### 3.3 `run_step2c_tests.sh`

- **Script Path:** [`tfib_experiments/run_step2c_tests.sh`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/tfib_experiments/run_step2c_tests.sh)
- **Purpose:** Compiles independent oracle, compiles `test_step2c_countermeasure_independence.c`, runs 9-test independence suite, executes 900-trial campaign via `tfib_experiment_runner`, and verifies zero SDC.
- **Execution Test Command:**
  ```bash
  "C:\Program Files\Git\bin\bash.exe" -c "./tfib_experiments/run_step2c_tests.sh"
  ```
- **Observed Result:**
  ```text
  Running Phase 2 Step 2C-A Build, Verification & Experiment Suite
  Working Directory: /c/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec
  ERROR: liboqs not found at /opt/homebrew/opt/liboqs.
  ```
- **Exit Code:** `1`
- **Critical Safety Hazard:**
  Lines 59–62 contain:
  ```bash
  ./tfib_experiments/tfib_experiment_runner tfib_experiments/phase2_step2c_trial_results.csv
  cp tfib_experiments/phase2_step2c_trial_results.csv phase2_step2c_trial_results.csv
  ```
  If run in an environment where `liboqs` were present, this script **would overwrite the canonical historical dataset**! This violates Research Evidence Preservation Rules.
- **Classification:** **UNREPRODUCIBLE ON HOST & DANGEROUS WITHOUT OUTPUT REDIRECTION**.

---

## 4. Fresh Isolated Reproductions Conducted During Phase 0

To fulfill the reproduction objective without overwriting historical datasets, all reproduction builds were executed in a dedicated timestamped directory:
`reproduction_runs/run_20261110_213500/`

### 4.1 Reproduction 1: NIST FIPS 203 & 204 Known Answer Tests (KAT)

- **Source Files:** `tests/test_fips_kats.c`, `tests/kat_mlkem*.c`, `tests/kat_mldsa*.c`
- **Build Command (GCC 13.2.0):**
  ```bash
  gcc -O3 -Wall -Wextra -std=c11 -I. -Ialgorithms/source_ref/mlkem -Ialgorithms/source_ref/mldsa \
    tests/test_fips_kats.c tests/kat_mlkem512.c tests/kat_mlkem768.c tests/kat_mlkem1024.c \
    tests/kat_mldsa44.c tests/kat_mldsa65.c tests/kat_mldsa87.c \
    reproduction_runs/run_20261110_213500/mlkem512.o \
    reproduction_runs/run_20261110_213500/mlkem768_kat.o \
    reproduction_runs/run_20261110_213500/mlkem1024.o \
    reproduction_runs/run_20261110_213500/mldsa44.o \
    reproduction_runs/run_20261110_213500/mldsa65_kat.o \
    reproduction_runs/run_20261110_213500/mldsa87.o \
    -o reproduction_runs/run_20261110_213500/test_fips_kats.exe
  ```
- **Execution Command:**
  ```powershell
  .\reproduction_runs\run_20261110_213500\test_fips_kats.exe
  ```
- **Exit Code:** `0`
- **Result:** **100% PASS across all 6 NIST algorithms:**
  - `[1/6] ML-KEM-512`: KeyGen PASS, Encaps PASS, Decaps PASS
  - `[2/6] ML-KEM-768`: KeyGen PASS, Encaps PASS, Decaps PASS
  - `[3/6] ML-KEM-1024`: KeyGen PASS, Encaps PASS, Decaps PASS
  - `[4/6] ML-DSA-44`: Sign PASS, Verify PASS, Tamper-Reject PASS (RC: -6)
  - `[5/6] ML-DSA-65`: Sign PASS, Verify PASS, Tamper-Reject PASS (RC: -6)
  - `[6/6] ML-DSA-87`: Sign PASS, Verify PASS, Tamper-Reject PASS (RC: -6)

---

### 4.2 Reproduction 2: Cleanroom Production Reproducer (400 Trials)

- **Source File:** `phase18_audit/production_reproducer.c`
- **Safety Preparation:** Source was copied to `reproduction_runs/run_20261110_213500/reproducer.c` with output redirected to `reproduction_runs/run_20261110_213500/raw_production_trials.csv` (preserving `phase18_audit/raw_production_trials.csv`).
- **Build Command (GCC 13.2.0):**
  ```bash
  gcc -O3 -Wall -Wextra -std=c11 -I. -Ialgorithms/source_ref/mlkem \
    reproduction_runs/run_20261110_213500/reproducer.c \
    reproduction_runs/run_20261110_213500/mlkem768_inst.o \
    reproduction_runs/run_20261110_213500/mlkem_fault_hooks.o \
    -o reproduction_runs/run_20261110_213500/reproducer.exe
  ```
- **Execution Command:**
  ```powershell
  .\reproduction_runs\run_20261110_213500\reproducer.exe
  ```
- **Exit Code:** `0`
- **Output Dataset:** `reproduction_runs/run_20261110_213500/raw_production_trials.csv`
- **Empirical Results (Verified via pandas):**
  - Total trials executed: **400**
  - `F12_CLEAN_BASELINE`: 100 trials $\to$ 100 `CLEAN_SUCCESS` (100% correct, 0 false aborts)
  - `F4_TRANSIENT_RECOVERY`: 100 trials $\to$ 100 `GENUINE_RECOVERY` (100% recovered on retry 1, $K_{\text{valid}}$ match)
  - `F5A_RECURRING_BITFLIP`: 100 trials $\to$ 100 `SAFE_FAIL_STOP` (100% fail-stop, $K_{\text{rej}}$ match)
  - `F5B_FORCE_VALUE_ZERO`: 100 trials $\to$ 100 `SAFE_FAIL_STOP` (100% fail-stop, $K_{\text{rej}}$ match)
  - **Silent Data Corruption (SDC):** **0 observed events across all 400 trials** ($0.00\%$)

---

### 4.3 Reproduction 3: Gate B Semantic Ledger Validator

- **Script Path:** [`research/phase18_gate_b/test_validator.py`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/research/phase18_gate_b/test_validator.py)
- **Execution Command:**
  ```powershell
  python research\phase18_gate_b\test_validator.py
  ```
- **Exit Code:** `0`
- **Result:** **11/11 test cases passed:**
  - `TEST_01_VALID_COMPLETE`: PASS (Verdict: COMPLETE)
  - `TEST_02_MISSING_CONDITION`: PASS (Verdict: PARTIAL_ABORTED)
  - `TEST_03_DUPLICATE_KEY`: PASS (Verdict: INVALID_LEDGER)
  - `TEST_04_INVALID_LIFECYCLE`: PASS (Verdict: INVALID_LEDGER)
  - `TEST_05_QUOTA_VIOLATION`: PASS (Verdict: INVALID_LEDGER)
  - `TEST_06_SEAL_TAMPERING_HASH`: PASS (Verdict: INVALID_LEDGER)
  - `TEST_07_SEAL_TAMPERING_PAYLOAD`: PASS (Verdict: INVALID_LEDGER)
  - `TEST_08_FALSE_SUCCESS_SEMANTICS`: PASS (Verdict: INVALID_LEDGER)
  - `TEST_09_MISSING_SEAL`: PASS (Verdict: INVALID_LEDGER)
  - `TEST_10_TRUNCATED_WRITE`: PASS (Verdict: INVALID_LEDGER)
  - `TEST_11_DANGLING_START`: PASS (Verdict: PARTIAL_ABORTED)

---

## 5. Summary of Reproduction Recommendations

1. **Decouple Oracle Dependency:** Replace the dynamic `liboqs` dependency with a standalone C reference implementation of FIPS 203 (already present in `algorithms/source_ref/mlkem/`) to make test runners self-contained and platform-independent.
2. **Abstract Toolchain Variables:** Replace hardcoded `clang` and `otool` in shell scripts with `${CC:-gcc}` and `${OBJDUMP:-objdump}`.
3. **Mandatory Output Redirection:** Update `run_step2c_tests.sh` to require an explicit output destination argument or auto-generate timestamped output directories, preventing inadvertent destruction of canonical datasets.

