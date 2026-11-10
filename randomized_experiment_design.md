# Randomized Fault-Injection Experiment Proposal

**Project:** Fault Resilience Analysis of Post-Quantum Cryptographic Implementations for Space Systems  
**Campaign Title:** Multi-Locus Randomized Fault-Injection Campaign for Post-Quantum ML-KEM-768: Comparative Evaluation of BASELINE, TFIB-REF, and TFIB-META  
**Status:** PROPOSED EXPERIMENTAL DESIGN (Phase 0 Audit Deliverable)  
**Authors:** Antigravity AI Engineering & Research Assistant (Pair Programming with Ayush)  
**Date:** November 10, 2026  

---

## 1. Research Objectives and Scope

The objective of this proposed campaign is to execute an exhaustive, statistically powered comparative evaluation of three architectural configurations for NIST FIPS 203 ML-KEM-768 decapsulation:
1. **BASELINE:** Standard FIPS 203 decapsulation with outer Fujisaki-Okamoto (FO) verification only.
2. **TFIB-REF:** Continuous dual-transform invariant monitoring backed by an independent reference twiddle constant table (`tfib_zetas_ref`) with autonomous golden restoration and localized register rollback.
3. **TFIB-META:** Continuous dual-transform invariant monitoring guarded by precomputed 16-bit metadata integrity tags (`tfib_zetas_tag`) with localized rollback and fail-stop escalation.

### Scientific Boundaries & Rules:
- **No Production Modification:** Evaluates production binaries via standardized compilation macros (`-DMLKEM_RESEARCH_FAULT_HOOKS`).
- **Simulated Register-Level Upsets:** Simulates architectural single-event transients (SETs) and single-event upsets (SEUs) latched into processor registers. Does not claim physical cyclotron beam radiation or physical fault injection.
- **Evidence Preservation:** Output ledgers will be written to a dedicated, timestamped experimental run directory (`experiments/campaign_YYYYMMDD_HHMMSS/`) with SHA-256 seal integrity.

---

## 2. Formal Hypotheses

1. **Hypothesis 1 (Transient Arithmetic Recovery):**  
   *Under randomized transient ALU and multiplier upsets ($L_1$), localized single-butterfly rollback in TFIB-REF and TFIB-META achieves a genuine recovery rate $\ge 99.0\%$ ($K_{\text{valid}}$ emitted), whereas BASELINE achieves $0.0\%$ recovery.*
2. **Hypothesis 2 (Twiddle Fault Differentiation):**  
   *Under operational twiddle factor memory corruption ($L_2$):*
   - *TFIB-REF achieves $\ge 98.0\%$ autonomous recovery via golden reference table restoration.*
   - *TFIB-META achieves $100.0\%$ safe fail-stop implicit rejection ($K_{\text{rej}}$).*
   - *BASELINE exhibits $0.0\%$ local detection (confirming Theorem 1), relying entirely on outer FO re-encryption containment.*
3. **Hypothesis 3 (Checker-State Fault Containment):**  
   *Perturbations directly injected into checker state (reference twiddles $L_3$, metadata tags $L_4$, or comparator decision logic $L_5$) never induce Silent Data Corruption (SDC = 0), resolving into transient self-healing or safe fail-stop implicit rejection.*
4. **Hypothesis 4 (Common-Mode Blindness and FO Robustness):**  
   *Under coordinated common-mode faults simultaneously corrupting operational and reference data ($L_6$), local detection is $0.0\%$, but downstream FO re-encryption suppresses SDC with $\ge 99.5\%$ containment, with any remaining trials being mathematically benign-equivalent.*
5. **Hypothesis 5 (Empirical Zero SDC Bound):**  
   *Across $N = 2{,}400$ active fault trials, zero Silent Data Corruption events will be observed ($SDC = 0$), establishing an exact one-sided $97.5\%$ Clopper-Pearson upper confidence bound $\le 0.15\%$.*

---

## 3. Experimental Variables and Factorial Design

### Table 3.1: Experimental Factor Space

| Dimension | Factor Levels | Description & Sampling Strategy |
|:---|:---|:---|
| **Architectural Arm** | 3 Levels | `BASELINE`, `TFIB-REF`, `TFIB-META` |
| **Cryptographic Vectors** | 200 Unique Pairs | 200 independently generated $(pk, sk, ct, ss)$ tuples derived using SHAKE-256 CSPRN seeds. |
| **Transform Sites** | 11 Transforms | 6 Forward Cooley-Tukey (T01–T03, T05–T07) and 5 Inverse Gentleman-Sande (T04, T08–T11). |
| **NTT Layers** | 7 Layers | Layers $1 \le \ell \le 7$ uniformly sampled. |
| **Butterfly Position** | 128 Indices | Butterfly index $0 \le b \le 127$ uniformly sampled within the target layer. |
| **Bit Position** | 16 Bit Positions | Bit index $0 \le \beta \le 15$ in 16-bit coefficients / twiddle scalars. |
| **Fault Permanence** | 2 Modes | **Transient** (single-cycle upset cleared on retry) vs **Persistent** (recurring fault re-applied on retry). |
| **Fault Loci ($L_1$–$L_7$)** | 7 Threat Loci | See Section 3.1 below. |

---

### 3.1 Fault Loci Taxonomy

1. **$L_1$ (Operational Arithmetic SEU):** Multiplier product $t$ or adder result in live CT/GS butterflies.
2. **$L_2$ (Operational Twiddle SEU):** Operational twiddle scalar $\zeta_{\text{op}}$ in memory array `mlk_zetas`.
3. **$L_3$ (Reference Twiddle SEU):** Reference twiddle scalar $\zeta_{\text{ref}}$ in checker table `tfib_zetas_ref`.
4. **$L_4$ (Metadata Tag SEU):** Precomputed tag in table `tfib_zetas_tag`.
5. **$L_5$ (Checker Logic SEU):** Bitflip in invariant comparator decision registers (`diff_c`, `sum_c`).
6. **$L_6$ (Coordinated Common-Mode):** Simultaneous identical bitflips applied to operational and reference tables.
7. **$L_7$ (Pre-Snapshot Memory):** Bitflip injected into input polynomial array $r[j]$ prior to snapshot latching.

---

## 4. Control Architecture

- **Clean Baseline Controls ($C_{\text{clean}}$):** Zero faults injected ($N = 200$ trials per arm, $600$ total). Validates that monitors and metadata checks cause zero false-alarm aborts and maintain 100% functional correctness.
- **Sham Controls ($C_{\text{sham}}$):** Arming hooks and invoking checker subroutines with a bitflip mask of `0x0000` ($N = 50$ per arm). Validates that hook instrumentation overhead introduces zero numerical side effects.
- **Positive SDC Controls ($C_{\text{pos}}$):** Standalone harness injecting corrupted shared secret bypass ($N = 50$). Validates that the verification harness reliably detects and flags SDC when an erroneous key is accepted.

---

## 5. Sample Size Determination and Statistical Power

### Table 5.1: Quota Allocation per Arm (Total $N = 3{,}000$ Trials)

| Fault Locus / Suite | BASELINE | TFIB-REF | TFIB-META | Combined Quota | Intended Primary Outcome |
|:---|:---:|:---:|:---:|:---:|:---|
| **Clean Baseline Controls** | 200 | 200 | 200 | **600** | `CLEAN_SUCCESS` (100%) |
| **$L_1$: Arithmetic Transient** | 100 | 100 | 100 | **300** | `GENUINE_RECOVERY` (REF/META) vs `FO_CONTAINED` (BASE) |
| **$L_1$: Arithmetic Persistent**| 100 | 100 | 100 | **300** | `SAFE_FAIL_STOP` (100%) |
| **$L_2$: Op Twiddle Transient** | 100 | 100 | 100 | **300** | Recovery (REF) vs Fail-Stop (META) vs Blind (BASE) |
| **$L_2$: Op Twiddle Persistent**| 100 | 100 | 100 | **300** | `SAFE_FAIL_STOP` (REF/META) vs `FO_CONTAINED` (BASE) |
| **$L_3$: Ref Twiddle (Trans/Pers)**| 0 | 100 | 0 | **100** | `GENUINE_RECOVERY` (Trans) / `SAFE_FAIL_STOP` (Pers) |
| **$L_4$: Meta Tag (Trans/Pers)**  | 0 | 0 | 100 | **100** | `GENUINE_RECOVERY` (Trans) / `SAFE_FAIL_STOP` (Pers) |
| **$L_5$: Checker Logic SEU**    | 50 | 100 | 100 | **250** | `GENUINE_RECOVERY` (Trans) / `SAFE_FAIL_STOP` (Pers) |
| **$L_6$: Coordinated Common-Mode**| 50 | 100 | 0 | **150** | `LOCAL_BLIND_FO_CONTAINED` (Theorem 1) |
| **$L_7$: Pre-Snapshot Memory**  | 100 | 100 | 100 | **300** | `LOCAL_BLIND_FO_CONTAINED` (Outer FO Failsafe) |
| **Sham Controls**              | 50 | 50 | 50 | **150** | `CLEAN_SUCCESS` (100%) |
| **Positive SDC Controls**      | 50 | 50 | 50 | **150** | `SDC_DETECTED_BY_HARNESS` (100%) |
| **Total Trials per Arm**       | **1,000** | **1,200** | **1,100** | **3,300** | Comprehensive Power |

### Statistical Power Analysis:
1. **Recovery Power:** Comparing transient recovery between BASELINE ($0\%$) and TFIB ($>98\%$):
   $$\text{Power } (1 - \beta) > 0.9999 \quad (\alpha = 0.001, n_1 = 100, n_2 = 100)$$
2. **SDC Upper Bound:** Across $n = 2{,}400$ active fault-injected trials across all arms, if zero SDC events occur ($k=0$):
   $$p_U = 1 - (0.025)^{1/2400} = 0.001535 \approx \mathbf{0.15\%}$$
   This improves the statistical upper bound on SDC risk by more than $3\times$ compared to the 750-trial campaign ($0.49\% \to 0.15\%$).

---

## 6. Execution Protocol and Safety Safeguards

1. **Self-Contained Executable Harness:** Compile `experiments/campaign_v3/campaign_runner.c` linking against `libtfib.a` and `mlkem768_inst.o`. Replace external `liboqs` with standalone TweetFIPS-202 to ensure full platform portability.
2. **Two-Phase JSONL Logging with Cryptographic Seal:**
   - Every trial records `START` and `FINALIZE` records in JSON Lines format.
   - Upon completion, emits terminal record `CAMPAIGN_SEAL` containing the SHA-256 hash of all preceding bytes.
   - Enforces automated validation via `validate_ledger.py` (Gate B).
3. **Zero Data Overwrite Protection:** The test harness automatically creates a unique timestamped execution directory:
   `experiments/runs/campaign_run_YYYYMMDD_HHMMSS/`
   Historical files (`phase2_step2c_trial_results.csv`, `raw_production_trials.csv`) are opened in read-only mode.

