# Architecture and Gap Audit: Toward a CSPRNG-Seeded Randomized Fault Campaign

**Project:** Fault Resilience Analysis of Post-Quantum Cryptographic Implementations for Space Systems  
**Protocol:** ASTRA-Sec: Post-Quantum End-to-End Secure Messaging and Delay-Tolerant Cryptographic Resilience for Space Networks  
**Case Study:** Software-Level Fault Resilience for ML-KEM-768: Dual-Transform NTT Invariant Monitoring, Localized Register Rollback, and Containment  
**Module:** Research Phase 3 — Task 3: CSPRNG-Seeded Randomized Fault-Injection Campaign  
**Date:** November 10, 2026  
**Auditor / Engineer:** Antigravity AI Engineering Assistant (Pair Programming with Ayush)  
**Host Environment:** Windows 11 Enterprise (Build 10.0.26300, x86_64), GCC 13.2.0 (MinGW-w64), Python 3.12.10  

---

## Table of Contents

1. [Executive Audit Summary](#1-executive-audit-summary)
2. [Existing Implementation Inventory](#2-existing-implementation-inventory)
3. [Historical Datasets and Audit Records](#3-historical-datasets-and-audit-records)
4. [Critical Gaps in Existing Fault-Injection Architecture](#4-critical-gaps-in-existing-fault-injection-architecture)
5. [CSPRNG Architecture Requirements](#5-csprng-architecture-requirements)
6. [Randomized Campaign Implementation Strategy](#6-randomized-campaign-implementation-strategy)
7. [Preservation and Non-Interference Boundaries](#7-preservation-and-non-interference-boundaries)

---

## 1. Executive Audit Summary

Phase 0 and Phase 1 established that the repository contains verified implementations of the ML-KEM-768 transform pipeline, dual-reference NTT monitoring (TFIB-REF), precomputed metadata tag monitoring (TFIB-META), and localized register rollback ($K \le 2$). Phase 2 established fresh, platform-labeled timing baselines ($60,000$ decapsulations on Windows 11 x86_64).

However, a thorough audit of historical campaign runners (`phase18_audit/production_reproducer.c`, `tfib_experiments/tfib_experiment_runner.c`, and `experiments/mlkem/mlkem_campaign_runner.c`) reveals a foundational experimental limitation: **fault selection and input generation relied predominantly on the standard C runtime `rand()` or deterministic linear formulas (`stage = (t % 7) + 1`, `b_idx = (t * 17) % 128`)**.

To elevate the experimental evidence from deterministic parameter sweeps to a statistically rigorous, randomized research campaign, this audit establishes:
1. The inventory of existing fault hooks and monitoring entry points.
2. The limitations of historical RNG approaches.
3. The design of a unified, cryptographically secure random number generator (CSPRNG) adapter with rejection sampling to eliminate modulo bias.
4. A multi-locus fault injection campaign comparing BASELINE, TFIB-REF, and TFIB-META over an initial 100-trial pilot followed by an extensive 3,300-trial execution.

---

## 2. Existing Implementation Inventory

### 2.1 Fault Injection Hooks (`algorithms/source_ref/mlkem_fault_hooks.h/c` & `tfib_implementation/tfib_hooks.c`)

The repository contains two layers of fault hooks:
1. **Low-Level Source Hooks (`mlkem_fault_hooks.c`):**
   - Active when `-DMLKEM_RESEARCH_FAULT_HOOKS` is defined.
   - Intercepts mid-NTT Cooley–Tukey butterflies: `hook_mid_ntt_pre_butterfly`, `hook_mid_ntt_post_mul`, `hook_mid_ntt_butterfly`.
   - Intercepts mid-InvNTT Gentleman–Sande butterflies: `hook_mid_invntt_pre_butterfly`, `hook_mid_invntt_post_diff`, `hook_mid_invntt_butterfly`.
   - Supports 5 fault types: `FAULT_TYPE_BIT_FLIP`, `FAULT_TYPE_ADDITIVE_GLITCH`, `FAULT_TYPE_RANDOM_REPLACEMENT`, `FAULT_TYPE_ZEROING`, `FAULT_TYPE_FORCE_VALUE`.
   - Controlled via global struct `g_mlkem_fault`.
2. **TFIB Countermeasure Hooks (`tfib_implementation/tfib_hooks.c` & `coverage_tfib_core.c`):**
   - Dispatches monitoring logic to `tfib_ref_monitor_ntt_butterfly` or `tfib_meta_monitor_ntt_butterfly`.
   - Supports 6 fault loci:
     - `TFIB_FAULT_NONE`: Clean baseline control.
     - `TFIB_FAULT_OP_TWIDDLE`: Bit-flip injected into operational twiddle $\zeta_{\text{op}}$.
     - `TFIB_FAULT_REF_TWIDDLE`: Bit-flip injected into independent reference twiddle $\zeta_{\text{ref}}$ (TFIB-REF).
     - `TFIB_FAULT_META_TAG`: Bit-flip injected into precomputed metadata tag $\text{tag}[k]$ (TFIB-META).
     - `TFIB_FAULT_SIMULTANEOUS`: Identical bit-flip injected simultaneously into both $\zeta_{\text{op}}$ and $\zeta_{\text{ref}}$ (Theorem 1 common-mode model).
     - `TFIB_FAULT_CHECKER_LOGIC`: Bit-flip in the decision arithmetic ($s \oplus 1$) simulating single-event upsets in the comparator ALU.
   - Controlled via global struct `g_tfib_fault`.

### 2.2 Coverage and Benchmark Infrastructure (Phases 1 & 2)

- `research_phase1_coverage/coverage_tracker.h/c`:
  - 1,792 unique operation bitmasks (`COVTRK_BITMAP_BYTES = 224`).
  - Tracks execution vs. monitoring, duplicate executions ($8,064$ duplicate events per decapsulation).
  - Can be enabled or disabled via `covtrk_set_enabled(bool)`.
- `research_phase2_benchmark/bench_decap.c`:
  - Dual-namespace linking (`mlkem768_clean.o` vs. `mlkem768_inst.o`).
  - Measures paired decapsulation latencies on identical keys across 6 configurations.

---

## 3. Historical Datasets and Audit Records

The repository contains three historical datasets that must remain strictly immutable:

| Dataset File | Trials | Scope / Focus | SHA-256 (Prefix) | Status |
|:---|:---:|:---|:---:|:---:|
| `tfib_experiments/phase2_step2c_trial_results.csv` | 900 | Step 2C-A Independence & Common-Mode Sweep | `97ec674171e365d3...` | **IMMUTABLE** |
| `phase18_audit/raw_production_trials.csv` | 400 | Production reproducer sweep (100 clean, 300 fault) | `9d5ca2dfc03dc0c8...` | **IMMUTABLE** |
| `adversarial_audit/raw_trials_audit.csv` | 500 | Adversarial twiddle, tag, and logic audit | `f28bb01bc6fa61d3...` | **IMMUTABLE** |

In all three historical datasets, the trial generation used deterministic formula sequences:
- `stage = (t % 7) + 1`
- `butterfly = (t * 17) % 128`
- `bit = (t % 15) + 1`
- `seed = 0x1337C0DE + t * 31`

While mathematically reproducible, these sweeps leave substantial portions of the parameter space un-sampled and do not simulate realistic stochastic radiation environments (single-event upsets).

---

## 4. Critical Gaps in Existing Fault-Injection Architecture

1. **Gap 3.1: Reliance on PRNG / Deterministic Sweeps:**
   - Previous runners used `rand()` (standard linear congruential generator) or deterministic strides.
   - `rand()` has short periods ($2^{31}-1$), poor spectral characteristics, and non-uniform low-order bits.
   - **Resolution:** Implement a dedicated OS-backed CSPRNG interface with native Windows CNG (`BCryptGenRandom`) and POSIX (`getrandom`).
2. **Gap 3.2: Modulo Bias in Parameter Sampling:**
   - Sampling a butterfly index via `rand() % 128` is unbiased only because 128 is a power of two.
   - However, sampling layers via `(rand() % 7) + 1` or bit positions via `(rand() % 15) + 1` incurs modulo bias when using non-power-of-two divisors on bounded integer ranges.
   - **Resolution:** Implement exact **rejection sampling** for all bounded selection routines.
3. **Gap 3.3: Incomplete Multi-Locus Fault Combinations:**
   - Historical suites tested either twiddle faults OR checker faults, rarely randomizing across directions (Forward vs. Inverse NTT), bit positions ($0..15$), and fault types (bit-flip, zeroing, additive glitch) within the same campaign.
   - **Resolution:** Design a unified multi-locus fault matrix covering 7 fault categories.
4. **Gap 3.4: Absence of Checkpointing and Resume:**
   - Historical runners ran all trials in a single monolithic loop. If interrupted, the experiment restarted from trial 0.
   - **Resolution:** Implement stateful checkpointing and trial resumption in the campaign runner.

---

## 5. CSPRNG Architecture Requirements

To satisfy cryptographic engineering rigor, the new CSPRNG module (`csprng_adapter.h/c`) must adhere to:

```mermaid
flowchart TD
    subgraph CSPRNG ["CSPRNG Adapter Architecture"]
        Mode{"Mode Selector"}
        Mode -->|Production Mode| OS["OS CSPRNG Engine"]
        OS --> Win["Windows: BCryptGenRandom()"]
        OS --> Posix["POSIX: getrandom() / /dev/urandom"]
        
        Mode -->|Deterministic Mode| XOF["Deterministic PRF Engine"]
        XOF --> Seed["32-Byte Master Seed"]
        Seed --> SHAKE["SHAKE-256 (FIPS 202 XOF)"]
        
        Win & Posix & SHAKE --> Raw["Uniform Byte Stream"]
        Raw --> Rej["Rejection Sampling Engine"]
        Rej --> Params["Uniform Bounded Parameters: (dir, layer, b_idx, bit)"]
    end
```

### Mandatory Constraints:
1. **Never Fall Back to `rand()`:** If OS CSPRNG fails, abort execution with explicit diagnostic return code. Never fall back to insecure PRNGs.
2. **Never Seed with Timestamps:** Production mode derives entropy directly from kernel pools (hardware interrupts, TPM, CPU RDRAND).
3. **Rejection Sampling Algorithm:**
   To select $x \in [0, U)$ uniformly from 32-bit random words $W$:
   $$\text{Threshold } T = 2^{32} - (2^{32} \pmod U)$$
   Reject any sample $W \ge T$; accept $x = W \pmod U$.
4. **Cryptographic Privacy:** Never log raw secret keys, private nonces, or seed phrases to output CSVs.

---

## 6. Randomized Campaign Implementation Strategy

### Experimental Phases:
1. **Phase 3A: Module Implementation & Unit Verification**
   - Implement `csprng_adapter.h` and `csprng_adapter.c`.
   - Implement automated unit tests: CSPRNG initialization, rejection sampling uniformity, deterministic reproducibility, boundary checks.
2. **Phase 3B: Pilot Campaign (100 Trials)**
   - Run 100 trials across all configurations and fault suites.
   - Verify outcome classification, trial ID uniqueness, output correctness verification, and CSV schema.
3. **Phase 3C: Production Campaign (3,300 Trials)**
   - Execute the 3,300-trial multi-locus randomized campaign.
   - Record per-trial execution latencies, detection events, recovery outcomes, and SDC suppression.
4. **Phase 3D: Statistical Validation & Confidence Bounding**
   - Recompute Wilson 95% confidence intervals and Clopper–Pearson upper bounds on zero-SDC observations.

---

## 7. Preservation and Non-Interference Boundaries

- **Zero Modifications to Production Cryptography:** `poly.c`, `kem.c`, `indcpa.c` remain 100% untouched.
- **Historical Evidence Preservation:** `phase2_step2c_trial_results.csv` and previous audit reports remain read-only.
- **Task 1 & Task 2 Deliverables:** All files in `research_phase1_coverage/` and `research_phase2_benchmark/` remain intact.
- **All New Artifacts Scoped to:** `research_phase3_randomized/`.

---
*Audit certified by Antigravity Research Assistant. Ready to proceed with CSPRNG adapter implementation.*

