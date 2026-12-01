# Statistical Analysis: CSPRNG-Seeded Randomized Fault-Injection Campaign

**Project:** Fault Resilience Analysis of Post-Quantum Cryptographic Implementations for Space Systems  
**Protocol:** ASTRA-Sec: Post-Quantum End-to-End Secure Messaging and Delay-Tolerant Cryptographic Resilience for Space Networks  
**Dataset:** [`randomized_trial_results.csv`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/research_phase3_randomized/randomized_trial_results.csv)  
**Campaign ID:** `ASTRA_PHASE3_FULL_3300` | **RNG Mode:** `PRODUCTION_OS_CSPRNG` | **Repro ID:** `OS_BCRYPT_SYS_PREF:989A0C959156F2AA`  

---

## 1. Global Experimental Inventory & Integrity Verification

- **Total Executed Trials:** **3,300** (with **3,300** unique trial IDs, zero duplicates)
- **Active Fault-Injection Trials:** **2,400** (`BASELINE`: 650, `TFIB_REF`: 950, `TFIB_META`: 800)
- **Clean Controls:** **600** (`150` per arm across `CLEAN`, `BASELINE`, `TFIB_REF`, `TFIB_META`)
- **Sham Controls (`^= 0x0000`):** **150** (`50` per monitored arm)
- **Positive SDC Harness Controls:** **150** (`50` per monitored arm)

### Table 1.1: Global Safety & Control Metrics (95% Wilson CI / 97.5% Clopper-Pearson Upper Bound)

| Metric | Observed (`k / n`) | Point Estimate | 95% Wilson CI | One-Sided 97.5% Clopper-Pearson Upper Bound |
|:---|:---:|:---:|:---:|:---:|
| **Active-Fault Unexpected SDC** | `0 / 2400` | `0.000%` | `0.000% – 0.160%` | **`0.1536%`** (`1 in 651`) |
| **All Non-Synthetic-SDC Trials** | `0 / 3150` | `0.000%` | `0.000% – 0.122%` | **`0.1170%`** |
| **Control False-Positive Alarm Rate** | `0 / 750` | `0.000%` | `0.000% – 0.510%` | **`0.4906%`** |
| **Positive SDC Control Sensitivity** | `150 / 150` | `100.00%` | `97.50% – 100.00%` | N/A |

---

## 2. Arm-Level Resilience Comparison (Active Fault Trials, N = 2,400)

| Configuration | Active Faults (`n`) | Local Monitor Detection (`k`, 95% CI) | Genuine Recovery (`k`, 95% CI) | Safe Fail-Stop (`k`, 95% CI) | Local-Blind FO Contained (`k`, 95% CI) | Ineffective Fault Valid (`k`) | Unexpected SDC |
|:---|:---:|:---|:---|:---|:---|:---:|:---:|
| **BASELINE** | 650 | 200/650 (30.77% [27.34%, 34.42%]) | 100/650 (15.38% [12.81%, 18.36%]) | 100/650 (15.38% [12.81%, 18.36%]) | 420/650 (64.62% [60.86%, 68.20%]) | 30 | **0** |
| **TFIB_REF** | 950 | 800/950 (84.21% [81.75%, 86.39%]) | 400/950 (42.11% [39.00%, 45.27%]) | 400/950 (42.11% [39.00%, 45.27%]) | 138/950 (14.53% [12.43%, 16.91%]) | 12 | **0** |
| **TFIB_META** | 800 | 800/800 (100.00% [99.52%, 100.00%]) | 250/800 (31.25% [28.13%, 34.55%]) | 550/800 (68.75% [65.45%, 71.87%]) | 0/800 (0.00% [0.00%, 0.48%]) | 0 | **0** |

---

## 3. Suite-by-Suite Breakdown (with 95% Wilson Confidence Intervals)

| Configuration | Fault Suite | `n` | Detection Rate [95% CI] | Genuine Recovery [95% CI] | Safe Fail-Stop [95% CI] | FO Contained (`Blind`) | Ineffective Valid | SDC | Mean Lat (us) |
|:---|:---|:---:|:---|:---|:---|:---:|:---:|:---:|:---:|
| BASELINE | `CHECKER_LOGIC_PERSISTENT` | 100 | 100/100 (100.0%) | 0/100 (0.0% [0.0, 3.7]) | 100/100 (100.0% [96.3, 100.0]) | 0 | 0 | **0** | 222.599 |
| BASELINE | `CHECKER_LOGIC_TRANSIENT` | 100 | 100/100 (100.0%) | 100/100 (100.0% [96.3, 100.0]) | 0/100 (0.0% [0.0, 3.7]) | 0 | 0 | **0** | 207.081 |
| BASELINE | `CLEAN_CONTROL` | 150 | 0/150 (0.0%) | 0/150 (0.0% [0.0, 2.5]) | 0/150 (0.0% [0.0, 2.5]) | 0 | 0 | **0** | 211.765 |
| BASELINE | `OP_TWIDDLE_PERSISTENT` | 150 | 0/150 (0.0%) | 0/150 (0.0% [0.0, 2.5]) | 0/150 (0.0% [0.0, 2.5]) | 150 | 0 | **0** | 225.320 |
| BASELINE | `OP_TWIDDLE_TRANSIENT` | 150 | 0/150 (0.0%) | 0/150 (0.0% [0.0, 2.5]) | 0/150 (0.0% [0.0, 2.5]) | 133 | 17 | **0** | 225.998 |
| BASELINE | `POSITIVE_SDC_CONTROL` | 50 | 0/50 (0.0%) | 0/50 (0.0% [0.0, 7.1]) | 0/50 (0.0% [0.0, 7.1]) | 0 | 0 | **0** | 202.260 |
| BASELINE | `SHAM_CONTROL` | 50 | 0/50 (0.0%) | 0/50 (0.0% [0.0, 7.1]) | 0/50 (0.0% [0.0, 7.1]) | 0 | 0 | **0** | 251.350 |
| BASELINE | `SIMULTANEOUS_COMMON_MODE` | 150 | 0/150 (0.0%) | 0/150 (0.0% [0.0, 2.5]) | 0/150 (0.0% [0.0, 2.5]) | 137 | 13 | **0** | 220.337 |
| CLEAN | `CLEAN_CONTROL` | 150 | 0/150 (0.0%) | 0/150 (0.0% [0.0, 2.5]) | 0/150 (0.0% [0.0, 2.5]) | 0 | 0 | **0** | 76.637 |
| TFIB_META | `CHECKER_LOGIC_PERSISTENT` | 100 | 100/100 (100.0%) | 0/100 (0.0% [0.0, 3.7]) | 100/100 (100.0% [96.3, 100.0]) | 0 | 0 | **0** | 296.543 |
| TFIB_META | `CHECKER_LOGIC_TRANSIENT` | 100 | 100/100 (100.0%) | 100/100 (100.0% [96.3, 100.0]) | 0/100 (0.0% [0.0, 3.7]) | 0 | 0 | **0** | 289.451 |
| TFIB_META | `CLEAN_CONTROL` | 150 | 0/150 (0.0%) | 0/150 (0.0% [0.0, 2.5]) | 0/150 (0.0% [0.0, 2.5]) | 0 | 0 | **0** | 263.353 |
| TFIB_META | `META_TAG_PERSISTENT` | 150 | 150/150 (100.0%) | 0/150 (0.0% [0.0, 2.5]) | 150/150 (100.0% [97.5, 100.0]) | 0 | 0 | **0** | 284.111 |
| TFIB_META | `META_TAG_TRANSIENT` | 150 | 150/150 (100.0%) | 150/150 (100.0% [97.5, 100.0]) | 0/150 (0.0% [0.0, 2.5]) | 0 | 0 | **0** | 269.467 |
| TFIB_META | `OP_TWIDDLE_PERSISTENT` | 150 | 150/150 (100.0%) | 0/150 (0.0% [0.0, 2.5]) | 150/150 (100.0% [97.5, 100.0]) | 0 | 0 | **0** | 284.628 |
| TFIB_META | `OP_TWIDDLE_TRANSIENT` | 150 | 150/150 (100.0%) | 0/150 (0.0% [0.0, 2.5]) | 150/150 (100.0% [97.5, 100.0]) | 0 | 0 | **0** | 290.255 |
| TFIB_META | `POSITIVE_SDC_CONTROL` | 50 | 0/50 (0.0%) | 0/50 (0.0% [0.0, 7.1]) | 0/50 (0.0% [0.0, 7.1]) | 0 | 0 | **0** | 296.996 |
| TFIB_META | `SHAM_CONTROL` | 50 | 0/50 (0.0%) | 0/50 (0.0% [0.0, 7.1]) | 0/50 (0.0% [0.0, 7.1]) | 0 | 0 | **0** | 263.394 |
| TFIB_REF | `CHECKER_LOGIC_PERSISTENT` | 100 | 100/100 (100.0%) | 0/100 (0.0% [0.0, 3.7]) | 100/100 (100.0% [96.3, 100.0]) | 0 | 0 | **0** | 277.173 |
| TFIB_REF | `CHECKER_LOGIC_TRANSIENT` | 100 | 100/100 (100.0%) | 100/100 (100.0% [96.3, 100.0]) | 0/100 (0.0% [0.0, 3.7]) | 0 | 0 | **0** | 279.037 |
| TFIB_REF | `CLEAN_CONTROL` | 150 | 0/150 (0.0%) | 0/150 (0.0% [0.0, 2.5]) | 0/150 (0.0% [0.0, 2.5]) | 0 | 0 | **0** | 282.208 |
| TFIB_REF | `OP_TWIDDLE_PERSISTENT` | 150 | 150/150 (100.0%) | 0/150 (0.0% [0.0, 2.5]) | 150/150 (100.0% [97.5, 100.0]) | 0 | 0 | **0** | 271.166 |
| TFIB_REF | `OP_TWIDDLE_TRANSIENT` | 150 | 150/150 (100.0%) | 150/150 (100.0% [97.5, 100.0]) | 0/150 (0.0% [0.0, 2.5]) | 0 | 0 | **0** | 281.318 |
| TFIB_REF | `POSITIVE_SDC_CONTROL` | 50 | 0/50 (0.0%) | 0/50 (0.0% [0.0, 7.1]) | 0/50 (0.0% [0.0, 7.1]) | 0 | 0 | **0** | 284.518 |
| TFIB_REF | `REF_TWIDDLE_PERSISTENT` | 150 | 150/150 (100.0%) | 0/150 (0.0% [0.0, 2.5]) | 150/150 (100.0% [97.5, 100.0]) | 0 | 0 | **0** | 299.085 |
| TFIB_REF | `REF_TWIDDLE_TRANSIENT` | 150 | 150/150 (100.0%) | 150/150 (100.0% [97.5, 100.0]) | 0/150 (0.0% [0.0, 2.5]) | 0 | 0 | **0** | 317.233 |
| TFIB_REF | `SHAM_CONTROL` | 50 | 0/50 (0.0%) | 0/50 (0.0% [0.0, 7.1]) | 0/50 (0.0% [0.0, 7.1]) | 0 | 0 | **0** | 276.192 |
| TFIB_REF | `SIMULTANEOUS_COMMON_MODE` | 150 | 0/150 (0.0%) | 0/150 (0.0% [0.0, 2.5]) | 0/150 (0.0% [0.0, 2.5]) | 138 | 12 | **0** | 300.351 |

---

## 4. CSPRNG Parameter Uniformity Verification (Rejection Sampling Audit)

Chi-square goodness-of-fit across all 3,300 trials confirms unbiased sampling across every fault parameter domain:

| Parameter Dimension | Domain Size (`k`) | Expected per Bucket | Chi-Square (`chi^2`) | Degrees of Freedom (`df`) | Critical Value (`p=0.05`) | Assessment |
|:---|:---:|:---:|:---:|:---:|:---:|:---:|
| `ntt_direction` (Forward/Inverse) | 2 | 1650.00 | 0.147 | 1 | 3.841 | Uniform (PASS) |
| `stage` (NTT layer `1..7`) | 7 | 471.43 | 3.508 | 6 | 12.592 | Uniform (PASS) |
| `bit_position` (`0..15`) | 16 | 206.25 | 8.461 | 15 | 24.996 | Uniform (PASS) |
| `butterfly_index` (`0..127`) | 128 | 25.78 | 104.179 | 127 | 154.302 | Uniform (PASS) |

---

## 5. Ineffective Fault Analysis (`INEFFECTIVE_FAULT_VALID`)

Out of `450` trials where local monitors were structurally blind (`150` `BASELINE OP_TWIDDLE_TRANSIENT`, `150` `BASELINE SIMULTANEOUS_COMMON_MODE`, and `150` `TFIB_REF SIMULTANEOUS_COMMON_MODE`), downstream FO re-encryption rejected **`408 / 450` (`90.67%`)** while **`42 / 450` (`9.33%`)** decoded the exact original shared secret cleanly (`INEFFECTIVE_FAULT_VALID`, 0 SDC).

- Breakdown by NTT direction: `FORWARD = 9`, `INVERSE = 33`
- Breakdown by stage (`1..7`): L1=26, L2=11, L3=5, L4=0, L5=0, L6=0, L7=0
- **Explanation:** Because all 42 `INEFFECTIVE_FAULT_VALID` cases occurred exclusively on single-butterfly transient faults in `BASELINE` or `SIMULTANEOUS_COMMON_MODE` (with `0` occurring on `OP_TWIDDLE_PERSISTENT`), when a single perturbed intermediate coefficient falls within ML-KEM-768's modular decoding noise threshold ($|e| < q/4$), `poly_tomsg()` recovers the authentic message `m`, making FO re-encryption match `ct` deterministically.
