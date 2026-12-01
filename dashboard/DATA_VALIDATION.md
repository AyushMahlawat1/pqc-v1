# Dashboard Data Validation & Quota Reconciliation Report

**Generated:** 2026-12-01  
**Source Script:** [`validate_datasets.py`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/dashboard/validate_datasets.py)

---

## 1. Recalculated Headline Metrics (Verified Directly from Raw CSVs)

| Metric | Expected Claim | Recalculated from Raw CSV | Status |
| :--- | :--- | :--- | :---: |
| Phase 3 Randomized Trials | `3,300` | `3,300` (`3,300` unique `trial_id`s) | VERIFIED |
| Phase 3 Active Fault Trials | `2,400` | `2,400` (`650` BASE + `950` REF + `800` META) | VERIFIED |
| Unexpected SDC (Active Faults) | `0 / 2,400` | `0 / 2,400` (`97.5%` CP upper bound: `0.1536%`) | VERIFIED |
| Clean + Sham False Alarms | `0 / 750` | `0 / 750` (`600` CLEAN + `150` SHAM) | VERIFIED |
| Positive SDC Harness Controls | `150 / 150` | `150 / 150` `HARNESS_SDC_DETECTED` | VERIFIED |
| Butterfly Executions / Decaps | `9,856` | `9,856` (`5,376` forward + `4,480` inverse) | VERIFIED |
| Unique Butterfly Operations | `1,792` | `1,792` (`896` forward + `896` inverse) | VERIFIED |
| Monitoring Coverage (Monitored) | `100.00%` | `100.00%` across `12/12` monitored experiments; `0.00%` on `EXP_CONTROL_UNMONITORED` | VERIFIED |
| TFIB-META Local Detection | `100.00%` | `800 / 800` (`100.00%`, 95% Wilson CI `[99.52%, 100.00%]`) | VERIFIED |
| TFIB-REF Local Detection | `84.21%` | `800 / 950` (`84.21%`, 95% Wilson CI `[81.75%, 86.39%]`) | VERIFIED |
| BASELINE Local Detection | `30.77%` | `200 / 650` (`30.77%`, 95% Wilson CI `[27.34%, 34.42%]`) | VERIFIED |
| Phase 2 Timing Measurements | `140,000` | `60,000` decapsulations + `80,000` isolated NTTs = `140,000` | VERIFIED |

---

## 2. Reconciled Discrepancies & Methodological Distinctions

1. **Overhead Definition: Mean of Paired Ratios vs. Ratio of Means (Phase 2):**
   - [`timing_aggregated_results.csv`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/research_phase2_benchmark/timing_aggregated_results.csv) reports the **mean of paired per-iteration ratios**, $\frac{1}{N}\sum_{i=1}^N (T_{\text{cfg}, i}/T_{\text{clean}, i} - 1)$: `+242.14%` (BASELINE), `+315.97%` (TFIB-REF), `+324.73%` (TFIB-META), `+407.69%` (TFIB-REF+Cov), `+410.90%` (TFIB-META+Cov).
   - Computing the **ratio of means**, $(\bar{T}_{\text{cfg}} / \bar{T}_{\text{clean}} - 1)$, yields `+235.59%`, `+308.58%`, `+320.52%`, `+398.31%`, and `+401.85%`, respectively. Both are computed dynamically and displayed explicitly in Tab 5.
2. **Post-Execution Quota Allocation Asymmetry (Phase 3):**
   - Arm active-fault quotas differ by design (`BASELINE=650`, `TFIB_REF=950`, `TFIB_META=800`) because `REF_TWIDDLE_*` targets `TFIB_REF` (`300`), `META_TAG_*` targets `TFIB_META` (`300`), and `SIMULTANEOUS_COMMON_MODE` evaluates `BASELINE` (`150`) and `TFIB_REF` (`150`).
   - Aggregate detection differences (`100.00%` vs `84.21%` vs `30.77%`) reflect those arm-specific suites and must **not** be interpreted as head-to-head superiority under identical fault distributions; Tab 4 highlights **matched-suite comparisons** (`OP_TWIDDLE_TRANSIENT`, `OP_TWIDDLE_PERSISTENT`, `CHECKER_LOGIC_TRANSIENT`, `CHECKER_LOGIC_PERSISTENT`).
3. **Phase 1 `EXP_D3_FAULT_META_TAG` Early Bridge Artifact:**
   - In [`coverage_summary.csv`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/research_phase1_coverage/coverage_summary.csv), `EXP_D3_FAULT_META_TAG` records `output_correct=0` alongside `recovered=1` because the Phase 1 coverage harness focused on monitoring event counts without resetting clean oracle ciphertext comparison on that early smoke test. In Phase 3 ([`randomized_trial_results.csv`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/research_phase3_randomized/randomized_trial_results.csv)), `META_TAG_TRANSIENT` verified `150/150` `GENUINE_RECOVERY` with `100%` oracle shared-secret match (`output_correct=1`).
