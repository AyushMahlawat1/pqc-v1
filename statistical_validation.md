# Statistical Audit and Empirical Confidence Validation

**Project:** Fault Resilience Analysis of Post-Quantum Cryptographic Implementations for Space Systems  
**Audited Dataset:** `tfib_experiments/phase2_step2c_trial_results.csv` (SHA-256: `cff3514948a3c86121f2f01f463beab3d82f099cbe7cf43eb03a55df8c5c7d81`)  
**Secondary Comparison Dataset:** `phase18_audit/raw_production_trials.csv` (SHA-256: `9d5ca2df7d4f9bfdcae5e1eec5781a5472855146c230677508da4f128c773950`)  
**Auditor:** Antigravity AI Engineering & Research Assistant (Pair Programming with Ayush)  
**Date of Audit:** November 10, 2026  

---

## 1. Verification of the Nine Canonical Assertions

The dataset `tfib_experiments/phase2_step2c_trial_results.csv` was programmatically audited using Python (Pandas 2.1.4, SciPy 1.17.1, NumPy 1.26.4). Every item mandated by the Phase 0 audit was verified:

### Table 1.1: Canonical Claim Verification Matrix

| Assertion # | Description | Mandated Value | Empirically Observed | Verification Status |
|:---:|:---|:---:|:---:|:---:|
| **1** | Total Records in File | Exactly 900 | **900** | **VERIFIED** |
| **2** | Clean Baseline Controls | Exactly 150 | **150** (`CLEAN_CONTROL`, `fault_activated == 0`) | **VERIFIED** |
| **3** | Fault-Activated Trials | Exactly 750 | **750** (`fault_activated == 1`) | **VERIFIED** |
| **4** | Monitor Detections | Exactly 600 | **600** (`monitor_detected == 1`) | **VERIFIED** |
| **5** | Genuine Local Recoveries | Exactly 250 | **250** (`recovered_success == 1`, `GENUINE_RECOVERY`) | **VERIFIED** |
| **6** | Safe Fail-Stops | Exactly 350 | **350** (`outcome_class == SAFE_FAIL_STOP`) | **VERIFIED** |
| **7** | Active FO Rejections (Local Blindness) | Exactly 147 | **147** (`LOCAL_BLIND_FO_CONTAINED`) | **VERIFIED** |
| **8** | Decoding-Preservation Outcomes | Exactly 3 | **3** (`INEFFECTIVE_FAULT_VALID`) | **VERIFIED** |
| **9** | Silent Data Corruption (SDC) | Exactly 0 | **0** (`silent_data_corruption == 0` for all 900) | **VERIFIED** |

---

## 2. Crosstabulation and Stratified Outcomes

Table 2.1 presents the cross-classification of experimental outcomes by countermeasure configuration:

### Table 2.1: Outcome Distribution by Countermeasure Architecture

| Configuration | Clean Success | Genuine Recovery | Ineffective Fault (Valid Key) | FO Contained (Local Blind) | Safe Fail-Stop | Total Trials |
|:---|:---:|:---:|:---:|:---:|:---:|:---:|
| **BASELINE** | 50 | 0 | 2 | 98 | 0 | **150** |
| **TFIB_META** | 50 | 100 | 0 | 0 | 200 | **350** |
| **TFIB_REF** | 50 | 150 | 1 | 49 | 150 | **400** |
| **Total** | **150** | **250** | **3** | **147** | **350** | **900** |

### Table 2.2: Outcome Distribution by Fault Suite

| Fault Suite | Injected Locus | Persistent? | Clean Success | Genuine Recovery | Ineffective Fault | FO Contained | Safe Fail-Stop | Total |
|:---|:---|:---:|:---:|:---:|:---:|:---:|:---:|:---:|
| `CLEAN_CONTROL` | None | No | 150 | 0 | 0 | 0 | 0 | **150** |
| `OP_TWIDDLE_TRANSIENT` | Operational Twiddle | No | 0 | 50 | 2 | 48 | 50 | **150** |
| `OP_TWIDDLE_PERSISTENT` | Operational Twiddle | Yes | 0 | 0 | 0 | 50 | 100 | **150** |
| `CHECKER_LOGIC_TRANSIENT` | Decision Logic | No | 0 | 100 | 0 | 0 | 0 | **100** |
| `CHECKER_LOGIC_PERSISTENT`| Decision Logic | Yes | 0 | 0 | 0 | 0 | 100 | **100** |
| `REF_TWIDDLE_TRANSIENT` | Reference Twiddle | No | 0 | 50 | 0 | 0 | 0 | **50** |
| `REF_TWIDDLE_PERSISTENT` | Reference Twiddle | Yes | 0 | 0 | 0 | 0 | 50 | **50** |
| `META_TAG_TRANSIENT` | Metadata Tag | No | 0 | 50 | 0 | 0 | 0 | **50** |
| `META_TAG_PERSISTENT` | Metadata Tag | Yes | 0 | 0 | 0 | 0 | 50 | **50** |
| `SIMULTANEOUS_COMMON_MODE`| Op + Ref Twiddle | No | 0 | 0 | 1 | 49 | 0 | **50** |
| **Total** | — | — | **150** | **250** | **3** | **147** | **350** | **900** |

---

## 3. Deep Dive: The 3 Decoding-Preservation Outcomes

Three trials in the dataset exhibited the outcome class `INEFFECTIVE_FAULT_VALID`:
- `trial_id == 57`: `BASELINE`, `OP_TWIDDLE_TRANSIENT`, Layer 1, Butterfly 119, Bit 8
- `trial_id == 92`: `BASELINE`, `OP_TWIDDLE_TRANSIENT`, Layer 1, Butterfly 74, Bit 13
- `trial_id == 429`: `TFIB_REF`, `SIMULTANEOUS_COMMON_MODE`, Layer 2, Butterfly 109, Bit 15

### Detailed Record Inspection:
```text
Trial 57:  config=BASELINE, suite=OP_TWIDDLE_TRANSIENT, layer=1, b=119, bit=8,  act=1, det=0, rec=0, correct=1, rej=0, sdc=0, status=0x5A5A5A5A
Trial 92:  config=BASELINE, suite=OP_TWIDDLE_TRANSIENT, layer=1, b=74,  bit=13, act=1, det=0, rec=0, correct=1, rej=0, sdc=0, status=0x5A5A5A5A
Trial 429: config=TFIB_REF, suite=SIMULTANEOUS_COMMON_MODE, layer=2, b=109, bit=15, act=1, det=0, rec=0, correct=1, rej=0, sdc=0, status=0x5A5A5A5A
```

### Mathematical & Cryptographic Explanation:
1. **LWE Error Tolerance and Message Decoding:**
   In ML-KEM-768, the decapsulation routine computes the inner-product difference:
   $$w = v - \text{InvNTT}(\hat{\mathbf{s}}^T \hat{\mathbf{u}}) \in R_q$$
   The decrypted candidate message $m' \in \{0, 1\}^{256}$ is obtained by decoding each coefficient $w_i \in \mathbb{Z}_q$:
   $$m'_i = \text{Decode}(w_i) = \begin{cases} 1 & \text{if } \left|w_i - \frac{q}{2}\right| < \frac{q}{4} \\ 0 & \text{otherwise} \end{cases}$$
   Because $q = 3329$, the rounding threshold centers around $\lceil q/4 \rceil = 832$ and $\lceil 3q/4 \rceil = 2497$.
2. **Threshold Ineffectiveness:**
   If a bitflip in a twiddle factor perturbs polynomial coefficients such that the error perturbation $e_i = \tilde{w}_i - w_i$ does not push any coefficient across the decision boundary, the decoded message is bit-for-bit identical to the true message: $m' = m$.
3. **Downstream Re-encryption Match:**
   Because $m' = m$, the re-encryption routine derives identical pseudorandom coins $(\bar{K}', r') = G(m \parallel H(c))$ and computes identical candidate ciphertext $c' = c$.
4. **Authentic Output Emitted:**
   The FO check evaluates $c' == c$ as TRUE (`fail == 0`). The routine emits the legitimate authentic key $K_{\text{valid}}$.
5. **Absence of SDC:**
   This outcome is **not Silent Data Corruption**, because the emitted key is the authentic, correct shared secret matching the independent oracle. It represents a benign, ineffective fault absorbed by lattice decoding tolerances.

---

## 4. Recalculation of Statistical Confidence Intervals

### 4.1 Statistical Formulas

1. **Wilson Score Confidence Interval (Two-Sided $100(1-\alpha)\%$, $\alpha=0.05$, $z = 1.95996$):**
   $$\hat{p} = \frac{k}{n}$$
   $$\text{CI}_{\text{Wilson}} = \frac{\hat{p} + \frac{z^2}{2n} \pm z \sqrt{\frac{\hat{p}(1-\hat{p})}{n} + \frac{z^2}{4n^2}}}{1 + \frac{z^2}{n}}$$

2. **Clopper-Pearson Exact Binomial Upper Bound (One-Sided $97.5\%$ for $k=0$ failures):**
   For zero observed events in $n$ independent Bernoulli trials:
   $$p_U = 1 - (\alpha)^{1/n} = 1 - (0.025)^{1/n}$$

---

### 4.2 Independent Numerical Calculations

All metrics were recomputed using the raw data in `tfib_experiments/phase2_step2c_trial_results.csv`:

#### 1. Zero SDC across Active Fault Trials ($k=0, n=750$):
- Point Estimate: $\hat{p} = 0.0000\%$ ($0 / 750$)
- Two-Sided 95% Wilson Score Interval:
  $$\text{CI} = [0.0000\%, 0.5096\%]$$
- One-Sided 97.5% Clopper-Pearson Exact Upper Bound:
  $$p_U = 1 - (0.025)^{1/750} = 1 - 0.995094 = 0.004906 = \mathbf{0.4906\%} \approx \mathbf{0.49\%}$$
- *Finding:* Matches the manuscript claim of $0.49\%$ Clopper-Pearson upper bound exactly!

#### 2. Zero SDC across All Campaign Trials ($k=0, n=900$):
- Point Estimate: $\hat{p} = 0.0000\%$ ($0 / 900$)
- Two-Sided 95% Wilson Score Interval:
  $$\text{CI} = [0.0000\%, 0.4250\%]$$
- One-Sided 97.5% Clopper-Pearson Exact Upper Bound:
  $$p_U = 1 - (0.025)^{1/900} = 0.004090 = \mathbf{0.4090\%} \approx \mathbf{0.41\%}$$

#### 3. Zero SDC across Production Cleanroom Trials ($k=0, n=300$, `raw_production_trials.csv`):
- Point Estimate: $\hat{p} = 0.0000\%$ ($0 / 300$)
- Two-Sided 95% Wilson Score Interval:
  $$\text{CI} = [0.0000\%, 1.2599\%] \approx \mathbf{[0.00\%, 1.26\%]}$$
- One-Sided 97.5% Clopper-Pearson Exact Upper Bound:
  $$p_U = 1 - (0.025)^{1/300} = 0.012217 = \mathbf{1.2217\%} \approx \mathbf{1.22\%}$$
- *Finding:* Matches the manuscript claim of $[0.00\%, 1.26\%]$ exactly!

#### 4. Monitor Detection Rate ($k=600, n=750$):
- Overall Point Estimate across all 750 active faults: $\hat{p} = 80.00\%$
- Two-Sided 95% Wilson Score Interval: $[76.99\%, 82.71\%]$
- **Stratified Detection by Countermeasure:**
  - **TFIB_META ($k=300, n=300$ active faults):**
    $$\hat{p} = 100.00\%, \quad 95\% \text{ Wilson CI: } [98.74\%, 100.00\%]$$
  - **TFIB_REF ($k=300, n=350$ active faults):**
    $$\hat{p} = 85.71\%, \quad 95\% \text{ Wilson CI: } [81.66\%, 88.99\%]$$
    *(Note: Exactly 50 trials were intentionally armed with `SIMULTANEOUS_COMMON_MODE`, where operational and reference twiddles were altered identically to demonstrate the mathematical boundaries of reference checking).*
  - **BASELINE ($k=0, n=100$ active faults):**
    $$\hat{p} = 0.00\%, \quad 95\% \text{ Wilson CI: } [0.00\%, 3.70\%]$$
    *(Empirically confirms Theorem 1 local invariant blindness: $0/100$ detections).*

#### 5. Genuine Recovery Rate ($k=250, n=250$):
- Evaluated over all transient fault configurations intended for recovery (150 in TFIB_REF, 100 in TFIB_META):
- Point Estimate: $\hat{p} = 100.00\%$ ($250 / 250$)
- Two-Sided 95% Wilson Score Interval:
  $$\text{CI} = [98.49\%, 100.00\%]$$

#### 6. Safe Fail-Stop Containment Rate ($k=350, n=350$):
- Evaluated over all persistent fault configurations (150 in TFIB_REF, 200 in TFIB_META):
- Point Estimate: $\hat{p} = 100.00\%$ ($350 / 350$)
- Two-Sided 95% Wilson Score Interval:
  $$\text{CI} = [98.91\%, 100.00\%]$$

---

## 5. Statistical Synthesis

Table 5.1 aggregates the verified statistical parameters for the manuscript and future publications:

### Table 5.1: Consolidated Statistical Parameter Registry

| Metric | Sample Size ($n$) | Successes ($k$) | Point Estimate | 95% Wilson Score CI | 97.5% Clopper-Pearson Bound |
|:---|:---:|:---:|:---:|:---:|:---:|
| **Production SDC Rate (Active)** | 300 | 0 | $0.00\%$ | $[0.00\%, 1.26\%]$ | $\le 1.22\%$ |
| **Campaign SDC Rate (Active)** | 750 | 0 | $0.00\%$ | $[0.00\%, 0.51\%]$ | $\le 0.49\%$ |
| **Campaign SDC Rate (All)** | 900 | 0 | $0.00\%$ | $[0.00\%, 0.43\%]$ | $\le 0.41\%$ |
| **Transient Recovery (F4)** | 100 | 100 | $100.00\%$ | $[96.30\%, 100.00\%]$ | — |
| **Persistent Fail-Stop (F5A+F5B)** | 200 | 200 | $100.00\%$ | $[98.12\%, 100.00\%]$ | — |
| **Campaign Genuine Recovery** | 250 | 250 | $100.00\%$ | $[98.49\%, 100.00\%]$ | — |
| **Campaign Safe Fail-Stop** | 350 | 350 | $100.00\%$ | $[98.91\%, 100.00\%]$ | — |
| **TFIB-META Monitor Detection** | 300 | 300 | $100.00\%$ | $[98.74\%, 100.00\%]$ | — |
| **TFIB-REF Monitor Detection** | 350 | 300 | $85.71\%$ | $[81.66\%, 88.99\%]$ | — |
| **Circular Verifier False-Pass** | 600 | 591 | $98.50\%$ | $[97.17\%, 99.21\%]$ | — |

