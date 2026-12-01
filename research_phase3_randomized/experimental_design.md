# Experimental Design Specification: CSPRNG-Seeded Randomized Fault Campaign

**Project:** Fault Resilience Analysis of Post-Quantum Cryptographic Implementations for Space Systems  
**Protocol:** ASTRA-Sec: Post-Quantum End-to-End Secure Messaging and Delay-Tolerant Cryptographic Resilience for Space Networks  
**Case Study:** Software-Level Fault Resilience for ML-KEM-768: Dual-Transform NTT Invariant Monitoring, Localized Register Rollback, and Containment  
**Module:** Research Phase 3 — Task 3: Comprehensive Experimental Design & Statistical Protocol  
**Date:** November 10, 2026  
**Auditor / Engineer:** Antigravity AI Engineering Assistant (Pair Programming with Ayush)  

---

## 1. Executive Protocol Summary

This document specifies the formal experimental methodology, statistical power design, randomization protocol, and outcome classification criteria for the randomized fault-injection campaign on NIST FIPS 203 ML-KEM-768.

The campaign evaluates four architectural configurations:
1. **BASELINE:** Native Cooley–Tukey / Gentleman–Sande transform monitoring consuming caller-supplied twiddles $\zeta_{\text{op}}$ (exhibits the Theorem 1 common-source blind spot).
2. **TFIB-REF (Strategy 1):** Continuous transform monitoring with an independent isolated reference twiddle table ($\zeta_{\text{ref}}$) and localized single-butterfly rollback ($K \le 2$).
3. **TFIB-META (Strategy 2):** Continuous transform monitoring with precomputed polyphase 16-bit metadata tags ($\tau_k$) and fail-stop containment.
4. **CLEAN (Control & Unprotected):** Standard un-instrumented FIPS 203 reference decapsulation establishing baseline false-alarm-free performance and operational oracle comparison.

---

## 2. CSPRNG Entropy and Uniformity Guarantees

### 2.1 Cryptographic Entropy Source
- **Operating System CSPRNG:** On Windows systems, random bytes are obtained directly from `BCryptGenRandom` using `BCRYPT_USE_SYSTEM_PREFERRED_RNG` via the CNG (Cryptography Next Generation) kernel security provider.
- **Entropy Certification:** Under Windows kernel architecture, entropy is collected from hardware interrupts, CPU jitter, and TPM/RDRAND hardware roots, satisfying NIST SP 800-90A/B requirements.
- **Fail-Stop Guarantee:** Any failure in `BCryptGenRandom` or buffer exhaustion terminates execution immediately (`abort()`). The runner **never** falls back to `rand()` or unseeded timestamps.

### 2.2 Rejection Sampling Protocol
To eliminate modulo bias across non-power-of-two ranges (such as selecting NTT stage $\ell \in \{1, \dots, 7\}$):
Given range $[min, max]$ with span $S = max - min + 1$:
1. A 32-bit unsigned random integer $X$ is sampled from the CSPRNG.
2. The rejection threshold is computed as $T = 2^{32} - (2^{32} \pmod S)$.
3. If $X \ge T$, $X$ is discarded and resampled until $X < T$.
4. The output is computed as $Y = min + (X \pmod S)$.
This guarantees an exact uniform probability $P(Y = y) = \frac{1}{S}$ for all $y \in [min, max]$.

### 2.3 Deterministic Reproducibility Mode
For verification and audit reproducibility, the runner supports `--deterministic <hex_seed>`.
- Master seed: 32 bytes (256 bits).
- PRF: SHAKE-256 stream cipher expanding master seed concatenated with a 64-bit stream identifier ($Seed \parallel StreamID$).
- This mode is strictly designated as **Deterministic Test Mode** and is documented as separate from live OS CSPRNG entropy.

---

## 3. Experimental Factorial Design

### Table 3.1: Factorial Parameter Dimensions

| Dimension | Domain / Factor Levels | Sampling Method | Purpose |
| :--- | :--- | :--- | :--- |
| **Architectural Arm** | `BASELINE`, `TFIB_REF`, `TFIB_META`, `CLEAN` | Quota allocation | Comparative evaluation of fault resilience |
| **Keypair Seeds** | $2^{256}$ keyspace | 64 bytes from CSPRNG | FIPS 203 key generation randomness ($d \parallel z$) |
| **Ciphertext Seeds** | $2^{256}$ message space | 32 bytes from CSPRNG | FIPS 203 encapsulation randomness ($m$) |
| **NTT Direction** | `FORWARD` (NTT), `INVERSE` (InvNTT) | Bernoulli ($p = 0.5$) | Multi-direction transform validation |
| **Transform Layer** | Stage $\ell \in \{1, 2, 3, 4, 5, 6, 7\}$ | Rejection sampling | Evaluates all 7 butterfly network depths |
| **Butterfly Index** | Index $b \in \{0, \dots, 127\}$ | Rejection sampling | Evaluates all 128 positions within layer |
| **Bit Position** | Bit $\beta \in \{0, \dots, 15\}$ | Rejection sampling | Evaluates all 16 bit loci in int16_t coefficients |
| **Persistence** | `Transient` (0) vs `Persistent` (1) | Bernoulli ($p = 0.5$) | SEU transient glitch vs SEFI stuck-at fault |
| **Fault Suite** | 7 primary suites + sham/SDC controls | Stratified quota | Microarchitectural fault locus isolation |

---

## 4. Quota Allocation and Statistical Power

The campaign executes a total sample of $N = 3{,}300$ trials:

### Table 4.1: Quota Breakdown Across Configurations

| Fault Suite | BASELINE | TFIB-REF | TFIB-META | CLEAN | Suite Total | Target Outcome Hypothesis |
| :--- | :---: | :---: | :---: | :---: | :---: | :--- |
| `CLEAN_CONTROL` | 150 | 150 | 150 | 150 | **600** | $100\%$ `CLEAN_SUCCESS`, $0\%$ false alarms |
| `OP_TWIDDLE_TRANSIENT` | 150 | 150 | 150 | 0 | **450** | REF: Recovery $\ge 98\%$; META: Fail-Stop; BASE: Blind FO |
| `OP_TWIDDLE_PERSISTENT`| 150 | 150 | 150 | 0 | **450** | Safe Fail-Stop ($100\%$) across protected arms |
| `REF_TWIDDLE_TRANSIENT` | 0 | 150 | 0 | 0 | **150** | REF: Self-healing retry & recovery ($100\%$) |
| `REF_TWIDDLE_PERSISTENT`| 0 | 150 | 0 | 0 | **150** | REF: Untrusted checker rejection $\rightarrow$ Safe Fail-Stop |
| `META_TAG_TRANSIENT` | 0 | 0 | 150 | 0 | **150** | META: Tag mismatch retry & recovery ($100\%$) |
| `META_TAG_PERSISTENT` | 0 | 0 | 150 | 0 | **150** | META: Safe Fail-Stop ($100\%$) |
| `SIMULTANEOUS_COMMON_MODE`| 150 | 150 | 0 | 0 | **300** | Theorem 1 Proof: Local Blind, FO Contained |
| `CHECKER_LOGIC_TRANSIENT`| 100 | 100 | 100 | 0 | **300** | ALU comparator glitch $\rightarrow$ Recovery |
| `CHECKER_LOGIC_PERSISTENT`| 100 | 100 | 100 | 0 | **300** | Permanent comparator defect $\rightarrow$ Safe Fail-Stop |
| `SHAM_CONTROL` | 50 | 50 | 50 | 0 | **150** | No-op injection $\rightarrow$ Zero side effects |
| `POSITIVE_SDC_CONTROL` | 50 | 50 | 50 | 0 | **150** | Harness positive control: deliberate SDC caught |
| **Total Trials per Arm** | **900** | **1,200** | **1,050** | **150** | **3,300** | Comprehensive statistical coverage |

---

## 5. Formal Outcome Classification Protocol

Each trial executes decapsulation and evaluates the returned 32-byte shared secret $ss_{\text{out}}$ against:
1. $ss_{\text{exp}}$: The mathematically expected valid shared secret from clean encapsulation.
2. $ss_{\text{rej}}$: The canonical FIPS 203 implicit rejection key $K_{\text{rej}} = \text{SHAKE-256}(z \parallel c, 32)$.

### Table 5.1: Mutually Exclusive Outcome Classes

| Outcome Class | Fault Injected | Monitor Detected | Rollback Recovered | $ss_{\text{out}} == ss_{\text{exp}}$ | $ss_{\text{out}} == ss_{\text{rej}}$ | Invariant Status |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| `CLEAN_SUCCESS` | No | No | No | Yes | No | Valid Decapsulation (`0x5A5A5A5A`) |
| `GENUINE_RECOVERY` | Yes | Yes | Yes | Yes | No | Valid Decapsulation (`0x5A5A5A5A`) |
| `SAFE_FAIL_STOP` | Yes | Yes | No | No | Yes | Suppressed / FO Rejection (`0xFFFFFFFF` / `0xA5A5A5A5`) |
| `LOCAL_BLIND_FO_CONTAINED`| Yes | No | No | No | Yes | Common-mode blind spot, caught by FO |
| `INEFFECTIVE_FAULT_VALID` | Yes | No | No | Yes | No | Perturbation absorbed by ML-KEM noise slack |
| `SILENT_DATA_CORRUPTION` | Yes | * | * | No | No | **CATASTROPHIC FAILURE: SDC DETECTED** |
| `HARNESS_SDC_DETECTED` | Yes (SDC injected) | * | * | No | No | Expected positive control detection |

---

## 6. Statistical Formulas and Inference Standards

### 6.1 Wilson Score Interval for Proportions
For observed successes $k$ in $n$ trials ($\hat{p} = k/n$) at confidence level $1 - \alpha = 0.95$ ($z_{1-\alpha/2} = 1.96$):
$$CI_{95\%} = \frac{\hat{p} + \frac{z^2}{2n} \pm z \sqrt{\frac{\hat{p}(1-\hat{p})}{n} + \frac{z^2}{4n^2}}}{1 + \frac{z^2}{n}}$$

### 6.2 Clopper–Pearson Exact Binomial Upper Bound for Zero SDC
When zero SDC events are observed ($k = 0$ out of $n$ active fault trials):
$$p_{\text{upper}} = 1 - \alpha^{1/n}$$
For a one-sided $97.5\%$ upper confidence bound ($\alpha = 0.025$):
$$p_{\text{upper}} = 1 - (0.025)^{1/n}$$
With $n = 2{,}400$ active fault trials:
$$p_{\text{upper}} = 1 - (0.025)^{1/2400} = 1 - \exp\left(\frac{\ln 0.025}{2400}\right) \approx \frac{3.6889}{2400} \approx 0.1537\% \quad (0.001537)$$
This provides a rigorous mathematical ceiling: even with zero observed SDC, the true underlying SDC probability is bounded above by $0.154\%$ at $97.5\%$ confidence.

---

## 7. Operational Workflow: Pilot to Full Campaign

```mermaid
flowchart TD
    A["Initialize CSPRNG (BCryptGenRandom)"] --> B["Run 100-Trial Pilot Campaign"]
    B --> C{"Pilot Validation:\nZero crashes?\nZero uncontained SDC?\nCorrect PRF divergence?"}
    C -->|No| D["Halt & Debug Microarchitectural State"]
    C -->|Yes| E["Run Full 3,300-Trial Campaign"]
    E --> F["Periodic State Checkpoint (Every 100 Trials)"]
    F --> G["Complete 3,300 Trials"]
    G --> H["Verify Deterministic Reproducibility Stream"]
    H --> I["Generate campaign_summary.csv & statistical_analysis.md"]
```

*Specification approved for Task 3 implementation.*

