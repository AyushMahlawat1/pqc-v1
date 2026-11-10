# Dynamic NTT Butterfly Coverage Validation Report

**Project:** Fault Resilience Analysis of Post-Quantum Cryptographic Implementations for Space Systems  
**Protocol:** ASTRA-Sec: Post-Quantum End-to-End Secure Messaging and Delay-Tolerant Cryptographic Resilience for Space Networks  
**Case Study:** Software-Level Fault Resilience for ML-KEM-768: Dual-Transform NTT Invariant Monitoring, Localized Register Rollback, and Containment  
**Module:** Research Phase 1 — Dynamic Butterfly-Level Monitoring Coverage Validation  
**Date:** November 10, 2026  
**Auditor / Engineer:** Antigravity AI Engineering Assistant (Pair Programming with Ayush)  
**Host Environment:** Windows 11, x86_64, GCC 13.2.0 (MinGW MSYS2), Python 3.12.10  

---

## Table of Contents

1. [Executive Summary](#1-executive-summary)
2. [Analytical Derivation of Butterfly Operations](#2-analytical-derivation-of-butterfly-operations)
3. [Dual Independent Validation Architecture](#3-dual-independent-validation-architecture)
4. [Empirical Experimental Results](#4-empirical-experimental-results)
5. [Formal Coverage Metrics and Definitions](#5-formal-coverage-metrics-and-definitions)
6. [Analysis of Operation Duplication](#6-analysis-of-operation-duplication)
7. [Detection of Unmonitored Execution Paths](#7-detection-of-unmonitored-execution-paths)
8. [Cross-Configuration Comparison](#8-cross-configuration-comparison)
9. [Resolution of Phase 0 Gap G2](#9-resolution-of-phase-0-gap-g2)

---

## 1. Executive Summary

In Phase 0 of this research, **Gap G2** was classified as `UNRESOLVED`: the canonical literature and existing repository documentation frequently cited *"9,856 monitored butterfly operations"* per ML-KEM-768 decapsulation, yet this figure was derived purely through analytical multiplication and aggregate scalar counters without dynamic per-butterfly instrumentation.

To empirically resolve this gap, we implemented a non-invasive, dynamic coverage instrumentation framework (`coverage_tracker.h`, `coverage_tracker.c`, and `coverage_tfib_core.c`) with zero modifications to production cryptographic source files. Across 13 controlled experiments encompassing clean baselines, TFIB-REF, TFIB-META, four distinct fault injection loci, repeated decapsulation cycles, and an unmonitored control mode, we established the following definitive empirical findings:

1. **Total Butterfly Executions:** Exactly **9,856** butterfly operations execute during a complete ML-KEM-768 decapsulation with Fujisaki–Okamoto (FO) re-encryption ($5,376$ forward Cooley–Tukey operations + $4,480$ inverse Gentleman–Sande operations).
2. **Unique Butterfly Operations:** Exactly **1,792** unique $(\text{direction}, \text{layer}, \text{butterfly\_idx})$ triples exist in the algorithm ($896$ forward + $896$ inverse).
3. **Dynamic Monitoring Coverage:** Exactly **100.00%** ($1,792 / 1,792$) of all unique executed butterfly operations are dynamically monitored under BASELINE, TFIB-REF, and TFIB-META.
4. **Expected-Operation Monitoring Coverage:** Exactly **100.00%** ($1,792 / 1,792$) of all analytically expected operations are reached and monitored. Exactly **0** operations are unreached; exactly **0** operations bypass monitoring under standard configuration.
5. **Operation Duplication:** All $1,792$ unique operations execute more than once ($6\times$ for forward butterflies across two $\text{polyvec}(k=3)$ passes; $5\times$ for inverse butterflies across one scalar $\text{poly}$, one $\text{polyvec}(k=3)$, and one scalar $\text{poly}$). Total duplicate execution events equal $8,064$.
6. **Integrity of Tracker:** In a negative-control experiment with monitoring deliberately bypassed, the tracker reported **0.00%** monitoring coverage and flagged exactly $1,792$ executed-but-unmonitored operations, proving that the measurement is dynamic and un-falsified.

---

## 2. Analytical Derivation of Butterfly Operations

### 2.1 Forward Cooley–Tukey NTT Decomposition

In ML-KEM-768 (FIPS 203), each polynomial $f \in R_q = \mathbb{Z}_q[X]/(X^{256} + 1)$ has degree $N = 256$ with modulus $q = 3329$. The forward NTT is computed via a 7-layer decimation-in-time Cooley–Tukey butterfly network.

At layer $\ell \in \{1, \dots, 7\}$:
- The coefficient stride length is $\text{len} = 256 / 2^\ell = 2^{8 - \ell}$.
- The number of butterfly blocks is $2^{\ell - 1}$.
- Each block computes $\text{len}$ butterfly operations.
- The total number of butterflies computed in layer $\ell$ is:
  $$\text{Butterflies per layer} = 2^{\ell - 1} \times \text{len} = 2^{\ell - 1} \times 2^{8 - \ell} = 2^7 = 128$$
- For all 7 layers, the butterflies per polynomial transform are:
  $$\text{Forward Butterflies per Poly} = 7 \times 128 = 896$$

### 2.2 Inverse Gentleman–Sande NTT Decomposition

The inverse NTT computes the map from NTT representation back to canonical polynomial representation using a Gentleman–Sande decimation-in-frequency butterfly network. It executes through layers $\ell \in \{7, \dots, 1\}$:
- At each layer $\ell$, exactly $128$ butterflies are evaluated.
- The total inverse butterflies per polynomial transform are:
  $$\text{Inverse Butterflies per Poly} = 7 \times 128 = 896$$

### 2.3 ML-KEM-768 Decapsulation Call Inventory

A standard ML-KEM-768 decapsulation (`crypto_kem_dec` / `mlkem768_dec_monitored`) executes two distinct cryptographic phases:

#### Phase I: IND-CPA Decryption (`mlk_indcpa_dec`)
1. Unpacks ciphertext vector $\mathbf{c}_1 = \mathbf{u} \in R_q^3$ and scalar $c_2 = v \in R_q$.
2. Performs forward NTT on $\mathbf{u}$: **3 scalar polynomial NTTs** ($3 \times 896 = 2,688$ forward butterflies).
3. Computes vector inner product with pre-transformed secret key $\hat{\mathbf{s}}^T \hat{\mathbf{u}}$.
4. Performs inverse NTT on the scalar product $w$: **1 scalar polynomial InvNTT** ($1 \times 896 = 896$ inverse butterflies).
5. Decodes decrypted message candidate $m' = \text{Decode}(v - w)$.

#### Phase II: Fujisaki–Okamoto Re-Encryption (`mlk_indcpa_enc_internal`)
To protect against chosen-ciphertext attacks, the decapsulation routine derives randomness $K, r' = G(m' \parallel H(c))$ and re-encrypts $m'$ using public key $\mathbf{A}, \mathbf{t}$:
1. Computes noise vector $\mathbf{s}'$ and performs forward NTT: **3 scalar polynomial NTTs** ($3 \times 896 = 2,688$ forward butterflies).
2. Computes matrix-vector product $\mathbf{A}^T \hat{\mathbf{s}}'$.
3. Performs inverse NTT on the resulting vector product $\mathbf{u}'$: **3 scalar polynomial InvNTTs** ($3 \times 896 = 2,688$ inverse butterflies).
4. Computes public key product $\mathbf{t}^T \hat{\mathbf{s}}'$ and performs inverse NTT: **1 scalar polynomial InvNTT** ($1 \times 896 = 896$ inverse butterflies).
5. Compares re-encrypted ciphertext $c'$ against input $c$.

### 2.4 Total Execution Inventory

$$\begin{aligned}
\text{Total Forward Butterflies} &= (3 + 3) \times 896 = 6 \times 896 = \mathbf{5{,}376} \\
\text{Total Inverse Butterflies} &= (1 + 3 + 1) \times 896 = 5 \times 896 = \mathbf{4{,}480} \\
\mathbf{\text{Grand Total Butterfly Executions}} &= 5{,}376 + 4{,}480 = \mathbf{9{,}856}
\end{aligned}$$

$$\begin{aligned}
\text{Unique Forward Operation IDs} &= 7 \times 128 = \mathbf{896} \\
\text{Unique Inverse Operation IDs} &= 7 \times 128 = \mathbf{896} \\
\mathbf{\text{Total Unique Operation IDs}} &= 896 + 896 = \mathbf{1{,}792}
\end{aligned}$$

---

## 3. Dual Independent Validation Architecture

To eliminate common-mode verification errors, the coverage validation system uses two completely decoupled paths:

```mermaid
flowchart TD
    subgraph PathA ["Path A: Analytical Loop-Bounds Validator (Independent)"]
        V1["NTT Theory Model"] --> V2["covtrk_build_expected_set()"]
        V2 --> V3["Expected Bitmap (1,792 bits)"]
    end

    subgraph PathB ["Path B: Dynamic Execution Instrumentation"]
        E1["poly.c / kem.c execution"] --> E2["hook_mid_ntt_butterfly()"]
        E2 --> E3["covtrk_record_execution()"]
        E3 --> E4["Executed Bitmap (224 bytes)"]
        E1 --> E5["native_ntt_monitor_butterfly()"]
        E5 --> E6["covtrk_record_monitoring()"]
        E6 --> E7["Monitored Bitmap (224 bytes)"]
    end

    V3 & E4 & E7 --> C1["covtrk_validate_coverage()"]
    C1 --> R1["Missing Ops: 0"]
    C1 --> R2["Extra Ops: 0"]
    C1 --> R3["Unmonitored Ops: 0"]
```

1. **Path A (Analytical):** Derived strictly from mathematical loop bounds in `covtrk_build_expected_set()`. It operates with zero cryptographic dependencies and zero hooks into runtime code.
2. **Path B (Empirical):** Populated exclusively by runtime hook calls (`hook_mid_ntt_butterfly`, `hook_mid_invntt_butterfly`, `native_ntt_monitor_butterfly`, `native_invntt_monitor_butterfly`) during actual decapsulation.
3. **Cross-Comparator:** `covtrk_validate_coverage()` performs bitwise comparisons between the expected bitmap and executed/monitored bitmaps, reporting any discrepancies.

---

## 4. Empirical Experimental Results

All experiments were executed on November 10, 2026 using `coverage_experiment_runner.exe`. Every trial was recorded in `coverage_results.csv` ($23,296$ per-butterfly records) and aggregated into `coverage_summary.csv` ($13$ experimental summary rows).

### Table 4.1: Empirical Campaign Summary Matrix

| Experiment ID | Configuration | Fault Injected | Total Exec Events | Unique Executed | Unique Monitored | Exec Coverage | Monitored Coverage | Unmonitored Unique Ops | Output Correct? |
|:---|:---|:---|:---:|:---:|:---:|:---:|:---:|:---:|:---:|
| `EXP_A_BASELINE` | BASELINE | None (Clean) | **9,856** | **1,792** | **1,792** | 100.00% | **100.00%** | 0 | YES |
| `EXP_B_TFIB_REF` | TFIB_REF | None (Clean) | **9,856** | **1,792** | **1,792** | 100.00% | **100.00%** | 0 | YES |
| `EXP_C_TFIB_META` | TFIB_META | None (Clean) | **9,856** | **1,792** | **1,792** | 100.00% | **100.00%** | 0 | YES |
| `EXP_D1_FAULT_OP_TWIDDLE` | TFIB_REF | Op Twiddle Bit-Flip | **9,856** | **1,792** | **1,792** | 100.00% | **100.00%** | 0 | YES (Recovered) |
| `EXP_D2_FAULT_REF_TWIDDLE` | TFIB_REF | Ref Twiddle Stuck-At | **9,856** | **1,792** | **1,792** | 100.00% | **100.00%** | 0 | YES (Fail-Stop) |
| `EXP_D3_FAULT_META_TAG` | TFIB_META | Metadata Tag Bit-Flip | **9,856** | **1,792** | **1,792** | 100.00% | **100.00%** | 0 | NO (FO Contain) |
| `EXP_D4_FAULT_CHECKER_LOGIC` | TFIB_REF | Checker Bit-Flip | **9,856** | **1,792** | **1,792** | 100.00% | **100.00%** | 0 | YES (Recovered) |
| `EXP_E_REPEATED_1` | TFIB_REF | None (Rep 1) | **9,856** | **1,792** | **1,792** | 100.00% | **100.00%** | 0 | YES |
| `EXP_E_REPEATED_2` | TFIB_REF | None (Rep 2) | **9,856** | **1,792** | **1,792** | 100.00% | **100.00%** | 0 | YES |
| `EXP_E_REPEATED_3` | TFIB_REF | None (Rep 3) | **9,856** | **1,792** | **1,792** | 100.00% | **100.00%** | 0 | YES |
| `EXP_E_REPEATED_4` | TFIB_REF | None (Rep 4) | **9,856** | **1,792** | **1,792** | 100.00% | **100.00%** | 0 | YES |
| `EXP_E_REPEATED_5` | TFIB_REF | None (Rep 5) | **9,856** | **1,792** | **1,792** | 100.00% | **100.00%** | 0 | YES |
| `EXP_CONTROL_UNMONITORED` | UNMONITORED | None (Negative Ctrl) | **9,856** | **1,792** | **0** | 100.00% | **0.00%** | **1,792** | YES |

---

## 5. Formal Coverage Metrics and Definitions

To prevent mathematical ambiguity, every coverage metric used in this audit is formally defined with explicit sets and denominators:

Let $\mathcal{O}_{\text{exp}}$ denote the set of analytically expected unique butterfly operation IDs:
$$\mathcal{O}_{\text{exp}} = \{ (d, \ell, b) \mid d \in \{0, 1\}, \ell \in \{1, \dots, 7\}, b \in \{0, \dots, 127\} \}, \quad |\mathcal{O}_{\text{exp}}| = 1{,}792$$

Let $\mathcal{O}_{\text{exec}}$ denote the set of unique butterfly operations observed during runtime execution:
$$\mathcal{O}_{\text{exec}} = \{ o \in \mathcal{O}_{\text{exp}} \mid \text{Count}_{\text{exec}}(o) \ge 1 \}$$

Let $\mathcal{O}_{\text{mon}}$ denote the set of unique butterfly operations for which invariant verification was actively executed:
$$\mathcal{O}_{\text{mon}} = \{ o \in \mathcal{O}_{\text{exec}} \mid \text{Count}_{\text{mon}}(o) \ge 1 \}$$

### Metric Definitions and Empirical Values

1. **Execution Coverage:**
   $$\text{Coverage}_{\text{exec}} = \frac{|\mathcal{O}_{\text{exec}}|}{|\mathcal{O}_{\text{exp}}|} \times 100\% = \frac{1{,}792}{1{,}792} \times 100\% = \mathbf{100.00\%}$$

2. **Monitoring Coverage (Conditional on Execution):**
   $$\text{Coverage}_{\text{mon}} = \frac{|\mathcal{O}_{\text{mon}}|}{|\mathcal{O}_{\text{exec}}|} \times 100\% = \frac{1{,}792}{1{,}792} \times 100\% = \mathbf{100.00\%}$$

3. **Expected-Operation Monitoring Coverage:**
   $$\text{Coverage}_{\text{exp\_mon}} = \frac{|\mathcal{O}_{\text{mon}}|}{|\mathcal{O}_{\text{exp}}|} \times 100\% = \frac{1{,}792}{1{,}792} \times 100\% = \mathbf{100.00\%}$$

4. **Executed-but-Unmonitored Set:**
   $$\mathcal{O}_{\text{unmon}} = \mathcal{O}_{\text{exec}} \setminus \mathcal{O}_{\text{mon}}, \quad |\mathcal{O}_{\text{unmon}}| = \mathbf{0} \quad (\text{Standard runs})$$
   $$|\mathcal{O}_{\text{unmon}}| = \mathbf{1{,}792} \quad (\text{Control run})$$

5. **Unreached Expected Operations:**
   $$\mathcal{O}_{\text{unreached}} = \mathcal{O}_{\text{exp}} \setminus \mathcal{O}_{\text{exec}}, \quad |\mathcal{O}_{\text{unreached}}| = \mathbf{0}$$

---

## 6. Analysis of Operation Duplication

Because $9,856$ total executions occur across $1,792$ unique operations, every single operation in the butterfly network is executed multiple times within a single decapsulation.

### Table 6.1: Per-Operation Execution Multiplicity

| Operation Direction | Unique Ops | Executions per Single Decapsulation | Total Executions | Caller Routine | Call Context |
|:---|:---:|:---:|:---:|:---|:---|
| **Forward NTT** | 896 | **6** | **5,376** | `mlk_polyvec_ntt(b)` ($3\times$), `mlk_polyvec_ntt(sp)` ($3\times$) | IND-CPA Decryption + FO Re-encryption |
| **Inverse NTT** | 896 | **5** | **4,480** | `mlk_poly_invntt(sb)` ($1\times$), `mlk_polyvec_invntt(b)` ($3\times$), `mlk_poly_invntt(v)` ($1\times$) | Inner product decode + FO Re-encryption |
| **Total** | **1,792** | **5.5 (mean)** | **9,856** | — | **Full Decapsulation Cycle** |

- **Operations executed $> 1\times$:** Exactly $1,792$ unique operations ($100\%$ of the unique domain).
- **Duplicate Execution Events:** $9,856 - 1,792 = \mathbf{8{,}064}$ duplicate events.
- **Significance for Fault Resilience:** A single persistent fault (such as a stuck-at bit in twiddle tables or registers) will not strike a butterfly once; it strikes that specific butterfly **6 times** if forward or **5 times** if inverse, propagating across multiple distinct polynomial contexts in both the decapsulation and re-encryption phases.

---

## 7. Detection of Unmonitored Execution Paths

A common risk in cryptographic coverage testing is a "tautological monitor" that marks operations as monitored simply because the function containing them was invoked.

To verify that the tracker detects genuine monitoring omissions, we conducted `EXP_CONTROL_UNMONITORED`:
- The full decapsulation routine executed identically, generating all $9,856$ butterfly executions.
- The monitoring hook `g_covtrk_monitoring_enabled` was toggled to `false`.
- **Result:**
  - `Unique Executed`: $1,792$
  - `Unique Monitored`: $0$
  - `Monitoring Coverage`: **0.00%**
  - `Executed but Unmonitored`: Exactly **1,792** unique operations.

This confirms that monitoring coverage is coupled to the actual execution of the invariant checking logic.

---

## 8. Cross-Configuration Comparison

All three countermeasure modes (BASELINE, TFIB-REF, and TFIB-META) achieve $100\%$ execution coverage and $100\%$ monitoring coverage over the 9,856 events:

| Metric | BASELINE | TFIB-REF | TFIB-META |
|:---|:---:|:---:|:---:|
| **Butterfly Execution Coverage** | 100.00% (1,792 / 1,792) | 100.00% (1,792 / 1,792) | 100.00% (1,792 / 1,792) |
| **Butterfly Monitoring Coverage** | 100.00% (1,792 / 1,792) | 100.00% (1,792 / 1,792) | 100.00% (1,792 / 1,792) |
| **Total Butterfly Monitoring Events** | 9,856 | 9,856 | 9,856 |
| **Reference Twiddle Verification** | NO (Uses operational zeta) | **YES** (Compares against `tfib_zetas_ref`) | NO (Uses precomputed tags) |
| **Integrity Tag Verification** | NO | NO | **YES** (Compares against `tfib_zetas_tag`) |
| **Arithmetic Invariant Check** | Difference + Sum Modulo 3329 | Difference + Sum Modulo 3329 | Difference + Sum Modulo 3329 |
| **Dynamic Rollback Capability** | Local recompute | Local repair via reference table | Local recompute (tag faults) / Fail-stop (twiddle faults) |

---

## 9. Resolution of Phase 0 Gap G2

In `research_gap_matrix.md`, Gap G2 was specified as:
> *"Dynamic 9,856-butterfly coverage not empirically instrumented — claimed analytically from NTT structure, but dynamic execution coverage bitmask never recorded."*

### Final Status: **RESOLVED**
- A formal 1,792-bit tracking bitmask and per-operation counters were implemented and executed against the real ML-KEM-768 transform pipeline.
- 100% of the 1,792 unique operations and 100% of the 9,856 total execution events were empirically verified.
- The 9,856 figure is established not as an analytical hypothesis, but as an **empirically measured invariant of standard ML-KEM-768 decapsulation**.

---
*Report certified by Antigravity Research Assistant. Raw datasets preserved in `research_phase1_coverage/coverage_results.csv` and `research_phase1_coverage/coverage_summary.csv`.*

