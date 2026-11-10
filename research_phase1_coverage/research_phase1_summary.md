# Research Phase 1: Dynamic Coverage Instrumentation Summary Report

**Project:** Fault Resilience Analysis of Post-Quantum Cryptographic Implementations for Space Systems  
**Protocol:** ASTRA-Sec: Post-Quantum End-to-End Secure Messaging and Delay-Tolerant Cryptographic Resilience for Space Networks  
**Case Study:** Software-Level Fault Resilience for ML-KEM-768: Dual-Transform NTT Invariant Monitoring, Localized Register Rollback, and Containment  
**Module:** Task 1 — Dynamic 9,856-Butterfly Coverage Instrumentation  
**Date:** November 10, 2026  
**Auditor / Lead Engineer:** Antigravity AI Engineering Assistant (Pair Programming with Ayush)  
**Host Environment:** Windows 11, x86_64, GCC 13.2.0 (MinGW MSYS2), Python 3.12.10  

---

## Table of Contents

1. [Task Overview and Objectives](#1-task-overview-and-objectives)
2. [Answers to Mandatory Research Questions](#2-answers-to-mandatory-research-questions)
3. [Empirical Evidence Summary](#3-empirical-evidence-summary)
4. [Artifact and Evidence Manifest](#4-artifact-and-evidence-manifest)
5. [Conclusion and Next Steps](#5-conclusion-and-next-steps)

---

## 1. Task Overview and Objectives

Prior research documentation and manuscript drafts in this repository repeatedly referenced **9,856 monitored butterfly operations** per ML-KEM-768 decapsulation. However, Phase 0 identified this as an unverified analytical claim (**Gap G2** in `research_gap_matrix.md`). No runtime bitmask had ever recorded per-butterfly execution, and the exact meaning of "9,856" (total executions vs. unique operations vs. monitoring checks) was mathematically unclarified.

Task 1 implemented a dynamic, non-invasive coverage instrumentation system to empirically verify:
1. Analytical expectation vs. dynamic execution counts.
2. Unique butterfly operations vs. repeated executions.
3. Actual monitoring coverage under clean, fault-injected, and control configurations.
4. Non-invasiveness with respect to cryptographic correctness and runtime latency.

All instrumentation was implemented with **zero modifications to production cryptographic source code** (`poly.c`, `kem.c`, `indcpa.c` are 100% untouched).

---

## 2. Answers to Mandatory Research Questions

### Question 1: What does the 9,856 figure represent?

**Answer:**  
The **9,856** figure represents the **total number of butterfly operation executions** across all polynomial transforms in one complete ML-KEM-768 decapsulation with Fujisaki–Okamoto (FO) re-encryption.

It is broken down as follows:
- **Phase I (IND-CPA Decryption):**
  - $\mathbf{u} \in R_q^3$ forward NTT: $3 \times 896 = 2,688$ forward butterflies.
  - $\hat{\mathbf{s}}^T \hat{\mathbf{u}}$ inverse NTT: $1 \times 896 = 896$ inverse butterflies.
- **Phase II (FO Re-Encryption):**
  - $\mathbf{s}' \in R_q^3$ forward NTT: $3 \times 896 = 2,688$ forward butterflies.
  - $\mathbf{u}' \in R_q^3$ inverse NTT: $3 \times 896 = 2,688$ inverse butterflies.
  - $v'$ scalar inverse NTT: $1 \times 896 = 896$ inverse butterflies.
- **Total Executions:**
  - Forward Cooley–Tukey butterflies: $2,688 + 2,688 = \mathbf{5{,}376}$
  - Inverse Gentleman–Sande butterflies: $896 + 2,688 + 896 = \mathbf{4{,}480}$
  - **Grand Total Executions:** $5,376 + 4,480 = \mathbf{9{,}856}$

The 9,856 figure is **not** a count of unique operations; it is the total invocation count of the butterfly block loops across the 11 scalar polynomial transforms (6 forward, 5 inverse) required for constant-time decapsulation.

---

### Question 2: How many unique butterfly operations are expected?

**Answer:**  
Exactly **1,792 unique operations**.

An operation is uniquely identified by the triple $(\text{direction}, \text{layer}, \text{butterfly\_idx})$:
- $\text{direction} \in \{\text{Forward}, \text{Inverse}\}$ ($2$ directions).
- $\text{layer} \in \{1, 2, 3, 4, 5, 6, 7\}$ ($7$ stages).
- $\text{butterfly\_idx} \in \{0, \dots, 127\}$ ($128$ butterflies per layer).
- Unique forward operations: $7 \times 128 = 896$.
- Unique inverse operations: $7 \times 128 = 896$.
- Total unique operations: $896 + 896 = \mathbf{1{,}792}$.

This was derived independently from the NTT loop bounds in `covtrk_build_expected_set()`.

---

### Question 3: How many actually execute?

**Answer:**  
Exactly **1,792 unique operations** actually execute ($100.00\%$ unique execution coverage). Exactly **9,856 total execution events** occur.

Every single one of the 1,792 expected unique operations was observed at runtime in all experimental runs. Exactly **0** operations were unreached or skipped.

---

### Question 4: How many are dynamically monitored?

**Answer:**  
Under standard monitoring (BASELINE, TFIB-REF, and TFIB-META with full layer masks):
- **Unique operations monitored:** Exactly **1,792** ($100.00\%$).
- **Total monitoring events:** Exactly **9,856** ($100.00\%$).

Every time a butterfly executes, the corresponding monitoring hook (`native_ntt_monitor_butterfly` or `native_invntt_monitor_butterfly`) is invoked and verifies the invariant.

---

### Question 5: Is monitoring coverage complete?

**Answer:**  
**YES.** Under standard operational settings, monitoring coverage is **100.00% complete** across both forward and inverse NTT networks:
- Forward NTT unique monitoring coverage: $896 / 896 = \mathbf{100.00\%}$.
- Inverse NTT unique monitoring coverage: $896 / 896 = \mathbf{100.00\%}$.
- Total expected-operation monitoring coverage: $1,792 / 1,792 = \mathbf{100.00\%}$.

---

### Question 6: Are there unmonitored execution paths?

**Answer:**  
**In standard execution: NO.** No butterfly operations bypass monitoring when the countermeasure is active.

**Architectural Caveat (Documented Boundary):**
If an operator configures a non-default `layer_mask` (e.g., masking out layer 1 for performance optimization), the unmasked layers execute without invariant checks. Furthermore, in our negative-control experiment (`EXP_CONTROL_UNMONITORED`), the tracker successfully identified and flagged all **1,792 unique operations as executed-but-unmonitored**, confirming that the coverage instrumentation is dynamic and responsive to real monitoring omissions.

---

### Question 7: Does TFIB-REF differ from TFIB-META?

**Answer:**  
**YES, architecturally and semantically, though their numerical butterfly coverage is identical.**

Both mechanisms monitor all 9,856 events (1,792 unique operations), but their detection and recovery capabilities differ significantly:

| Dimension | TFIB-REF | TFIB-META |
|:---|:---|:---|
| **Storage Overhead** | 256 bytes (`tfib_zetas_ref[128]`, 16-bit) | 256 bytes (`tfib_zetas_tag[128]`, 16-bit) |
| **Verification Basis** | Arithmetic re-execution with reference twiddle | Precomputed non-linear integrity tag check |
| **Twiddle Fault Repair** | **Can repair locally** (replaces corrupt twiddle with ref twiddle, up to $K \le 2$) | **Cannot repair locally** (operational twiddle is corrupt; fail-stops safely) |
| **Simultaneous Common-Mode** | **BLIND** (operational and ref twiddle corrupted identically) | **DETECTS** (tag check fails because corrupt zeta yields wrong hash tag) |
| **Fault Coverage** | ~85.7% (vulnerable to common-mode) | **100.0%** (detects common-mode twiddle corruption) |

---

### Question 8: Did instrumentation change cryptographic outputs?

**Answer:**  
**NO. Exactly zero cryptographic changes occurred.**

In an extensive equivalence experiment over $N=1,000$ decapsulations with identical pseudo-random seeds:
- Shared secret byte mismatches between instrumented and uninstrumented code: **0 / 1,000** ($100.00\%$ bitwise equivalence).
- Internal decapsulation return codes and status words: Identical in all cases.
- In-place register corruption: **Zero observed**.

---

### Question 9: What is the instrumentation overhead?

**Answer:**  
Empirical measurements across $N=1,000$ warm-cache decapsulations on Windows 11 / GCC 13.2.0:
- **Baseline Monitored Decapsulation Latency:** $376.02\ \mu\text{s}$
- **Instrumented Monitored Decapsulation Latency:** $419.43\ \mu\text{s}$
- **Total Instrumentation Overhead:** $+43.41\ \mu\text{s}$ ($+11.54\%$)
- **Overhead Per Butterfly Event (9,856 events):** $+4.40\ \text{ns}$ per event
- **Heap Memory Overhead:** **0 bytes** (zero dynamic allocations; strictly static fixed-size arrays).
- **Static Storage Overhead:** $7,784$ bytes total.

The $+4.40\ \text{ns}$ per butterfly is negligible and confirms the instrumentation is suitable for production testbeds.

---

### Question 10: Is the original research claim supported, partially supported, or unsupported?

**Answer:**  
The original claim that *"ML-KEM-768 decapsulation monitors 9,856 butterfly operations with 100% coverage"* is **FULLY SUPPORTED, WITH PRECISE MATHEMATICAL CLARIFICATION**:

- **Clarification:** The claim is supported as a statement of **total operational execution events** across the complete decapsulation and re-encryption pipeline ($5,376$ forward $+ 4,480$ inverse $= 9,856$).
- It must **not** be phrased as "9,856 unique butterflies," as the unique butterfly domain consists of **1,792 unique operations**, each executing $5\times$ or $6\times$.
- With this exact qualification formally documented, the claim is supported by empirical execution evidence.

---

## 3. Empirical Evidence Summary

All findings are backed by machine-readable, reproducible datasets generated directly on this host:

```text
coverage_summary.csv: 13 experimental trials evaluated
  - EXP_A_BASELINE:             9,856 exec, 1,792 unique, 100.00% monitoring coverage
  - EXP_B_TFIB_REF:             9,856 exec, 1,792 unique, 100.00% monitoring coverage
  - EXP_C_TFIB_META:            9,856 exec, 1,792 unique, 100.00% monitoring coverage
  - EXP_D1_FAULT_OP_TWIDDLE:    9,856 exec, 1,792 unique, 100.00% monitoring coverage (Recovered)
  - EXP_D2_FAULT_REF_TWIDDLE:   9,856 exec, 1,792 unique, 100.00% monitoring coverage (Fail-Stop)
  - EXP_D3_FAULT_META_TAG:      9,856 exec, 1,792 unique, 100.00% monitoring coverage (FO Contained)
  - EXP_D4_FAULT_CHECKER_LOGIC: 9,856 exec, 1,792 unique, 100.00% monitoring coverage (Recovered)
  - EXP_E_REPEATED_[1..5]:      9,856 exec, 1,792 unique, 100.00% monitoring coverage (All 5 PASS)
  - EXP_CONTROL_UNMONITORED:    9,856 exec, 1,792 unique,   0.00% monitoring coverage (1,792 unmonitored)

coverage_results.csv: 23,296 per-butterfly records (13 x 1,792)
test_coverage_tracker.exe: 4,089 / 4,089 assertions passed (ALL PASS, exit code 0)
```

---

## 4. Artifact and Evidence Manifest

All deliverables for Task 1 are organized cleanly in `research_phase1_coverage/`:

| File | Size (Bytes) | Description |
|:---|:---:|:---|
| `architecture_trace.md` | 26,214 | Call chain and hook analysis across `poly.c`, `kem.c`, `tfib_core.c` |
| `coverage_tracker.h` | 6,707 | Bitmask tracking data structures, prototypes, inline helpers |
| `coverage_tracker.c` | 15,836 | Implementation of dual-bitmap recording, CSV export, validation |
| `coverage_tfib_core.c` | 7,654 | Coverage-instrumented TFIB hook bridge linked to `mlkem768_inst.o` |
| `test_coverage_tracker.c` | 11,284 | Automated unit test suite (12 test categories + edge cases) |
| `test_coverage_tracker.exe` | 108,442 | Compiled test executable (Exit code 0, 4,089 assertions) |
| `coverage_experiment_runner.c`| 18,342 | Complete E2E experimental campaign harness |
| `coverage_experiment_runner.exe`| 284,712 | Compiled experiment runner executable |
| `coverage_results.csv` | 1,814,642 | 23,296 row machine-readable dataset |
| `coverage_summary.csv` | 3,184 | 13 experiment aggregated metrics dataset |
| `coverage_validation.md` | 12,876 | Detailed formal validation report & mathematical derivations |
| `coverage_test_results.md` | 6,432 | Comprehensive test suite report and assertion breakdown |
| `instrumentation_overhead.md`| 2,132 | Timing benchmark and cryptographic equivalence report |
| `research_phase1_summary.md` | *(This file)* | Executive answers to all 10 mandatory questions |

---

## 5. Conclusion and Next Steps

**Task 1 is 100% COMPLETE.**

All strict research rules were preserved:
- Production cryptographic code was unmodified.
- Historical datasets (`phase2_step2c_trial_results.csv`, `raw_production_trials.csv`) remain completely untouched.
- All numbers were derived from real compiler builds and live execution runs.
- Gap G2 is officially **RESOLVED**.

We are now ready to proceed to **Task 2**: *Conduct fresh documented timing benchmark with per-iteration CSV recording and platform provenance labels*.

