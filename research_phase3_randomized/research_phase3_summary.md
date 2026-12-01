# Research Phase 3 Summary: CSPRNG-Seeded Randomized Fault Campaign

**Project:** Fault Resilience Analysis of Post-Quantum Cryptographic Implementations for Space Systems  
**Protocol:** ASTRA-Sec: Post-Quantum End-to-End Secure Messaging and Delay-Tolerant Cryptographic Resilience for Space Networks  
**Case Study:** Software-Level Fault Resilience for ML-KEM-768: Dual-Transform NTT Invariant Monitoring, Localized Register Rollback, and Containment  
**Module:** Task 3 — CSPRNG-Seeded Randomized Fault-Injection Campaign  
**Status:** **COMPLETE & VALIDATED**  

---

## 1. Key Deliverables & Verification Results

- **CSPRNG Verification:** [`test_csprng_adapter.c`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/research_phase3_randomized/test_csprng_adapter.c) passed **95,011 / 95,011** assertions (Windows CNG `BCryptGenRandom` + SHAKE-256 deterministic test mode + rejection sampling).
- **Clean Oracle Check:** [`test_derand.c`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/research_phase3_randomized/test_derand.c) passed `KeyGen: 0, Encaps: 0, Decaps: 0, SS Match: YES`.
- **100-Trial Pilot:** [`pilot_trial_results.csv`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/research_phase3_randomized/pilot_trial_results.csv) completed **100 / 100** trials (`0` unexpected SDC, `0` false alarms, `0` sham anomalies).
- **Full 3,300-Trial Campaign:** [`randomized_trial_results.csv`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/research_phase3_randomized/randomized_trial_results.csv) completed **3,300 / 3,300** trials under `PRODUCTION_OS_CSPRNG` (`OS_BCRYPT_SYS_PREF:989A0C959156F2AA`).
- **Deterministic Reproducibility & Checkpoint/Resume:** Stopping a deterministic SHAKE-256 run at trial 43 and resuming via `--resume` reproduced **100 / 100** rows bit-for-bit (excluding wall-clock `execution_time_ns`).

## 2. Principal Experimental Findings

1. **Zero Unexpected Silent Data Corruption:** `0 / 2,400` active-fault trials (and `0 / 3,150` non-positive-control trials) yielded SDC, giving an exact one-sided 97.5% Clopper–Pearson upper bound of **`0.154%`** over active faults (`0.117%` combined).
2. **TFIB-REF vs. BASELINE on Operational Twiddle Upsets:** On `OP_TWIDDLE_TRANSIENT`, `BASELINE` had **0.0% (0/150)** local detection due to Theorem 1 blindness, whereas `TFIB-REF` achieved **100.0% (150/150)** detection and **100.0% (150/150)** autonomous local recovery (`GENUINE_RECOVERY`, 95% CI `[97.50%, 100.00%]`). On `OP_TWIDDLE_PERSISTENT`, `TFIB-REF` escalated **100.0% (150/150)** to `SAFE_FAIL_STOP`.
3. **TFIB-META Containment:** `TFIB-META` detected **100.0% (800/800)** of all injected faults (including `300/300` operational twiddle corruptions escalated to `SAFE_FAIL_STOP`, `150/150` transient metadata tag recoveries, `150/150` persistent metadata fail-stops, and `200/200` comparator logic faults).
4. **Common-Mode Failure Boundary (Theorem 1):** Under `SIMULTANEOUS_COMMON_MODE` (`300` trials split across `BASELINE` and `TFIB-REF`), local monitors detected **0.0% (0/300)**, while outer Fujisaki–Okamoto re-encryption contained **275/300 (91.67%)** via implicit rejection and ML-KEM noise slack preserved exact key agreement in **25/300 (8.33%)**, leaving **0/300 SDC**.
5. **Control & Oracle Discipline:** `0 / 750` false alarms across `CLEAN_CONTROL` (`600`) + `SHAM_CONTROL` (`150`), and `150 / 150` (`100.0%`) synthetic SDC catch rate on `POSITIVE_SDC_CONTROL`.

## 3. File Inventory (`research_phase3_randomized/`)

- Source & Bridge: `csprng_adapter.h/c`, `phase3_tfib_bridge.h/c`, `randomized_campaign_runner.c`, `test_csprng_adapter.c`, `test_derand.c`
- Analysis & Datasets: `analyze_campaign.py`, `pilot_trial_results.csv`, `randomized_trial_results.csv`, `campaign_summary.csv`
- Documentation: `architecture_and_gap_audit.md`, `fault_model.md`, `experimental_design.md`, `statistical_analysis.md`, `research_phase3_summary.md`
