# Presentation Results Summary — Fault Resilience Analysis of ML-KEM-768

**Permanent Research Title:** *Fault Resilience Analysis of Post-Quantum Cryptographic Implementations for Space Systems*  
**Protocol:** *ASTRA-Sec: Post-Quantum End-to-End Secure Messaging and Delay-Tolerant Cryptographic Resilience for Space Networks*  
**Case Study:** *Software-Level Fault Resilience for ML-KEM-768: Dual-Transform NTT Invariant Monitoring, Localized Register Rollback, and Containment*  
**Platform:** Windows 11 x86_64 (`11th Gen Intel Core i7-1165G7 @ 2.80GHz`), GCC 13.2.0 (`-O3`)  

---

## 1. End-to-End Experimental Evidence Summary

| Research Phase | Key Experiment / Artifact | Sample Size / Scope | Verified Primary Result |
| :--- | :--- | :--- | :--- |
| **Phase 0** | Canonical Historical Audit & FIPS KATs | 900 canonical trials; 29 manifest files; 6 FIPS algos | **29/29** SHA-256 intact; **18/18** KATs PASS; **0/900** SDC |
| **Phase 1** | Dynamic Butterfly Coverage (`coverage_experiment_runner`) | 13 experiments; `23,296` CSV rows | **1,792 / 1,792** unique ops & **9,856 / 9,856** execs (`100.00%`); **0/1,000** mismatches |
| **Phase 2** | Fresh Paired Timing Benchmark (`bench_decap`, `bench_isolated_ntt`) | `60,000` decapsulations; `80,000` isolated NTT runs | Clean: `42.372 us`; BASE: `142.195 us` (+242.14%); REF: `173.126 us` (+315.97%); META: `178.182 us` (+324.73%) |
| **Phase 3** | CSPRNG Randomized Fault Campaign (`randomized_campaign_runner`) | `3,300` CSPRNG trials (`2,400` active faults + `900` controls) | **0 / 2,400** unexpected SDC (97.5% CP upper bound: **`0.1536%`**); **0 / 750** false alarms |

---

## 2. Phase 3 CSPRNG Campaign Highlights (`N = 3,300`)

**Entropy & Unbiased Sampling:** Windows CNG `BCryptGenRandom` (`OS_BCRYPT_SYS_PREF:989A0C959156F2AA`) with rejection sampling across direction (`chi^2 = 0.147`), stage 1..7 (`chi^2 = 3.508`), bit 0..15 (`chi^2 = 8.461`), and butterfly 0..127 (`chi^2 = 104.179`) — all uniform ($p > 0.05$). Deterministic SHAKE-256 checkpoint/resume verified **100 / 100** rows bit-for-bit identical after stopping at trial 43.

### Comparative Countermeasure Matrix (Active Fault Trials, `N = 2,400`)

| Configuration | Active Faults (`n`) | Local Detection | Genuine Recovery | Safe Fail-Stop | Local-Blind FO Contained | Ineffective Fault Valid | Unexpected SDC |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **BASELINE** | 650 | **30.77%** (200/650) | 15.38% (100) | 15.38% (100) | 64.62% (420) | 30 | **0** |
| **TFIB-REF** | 950 | **84.21%** (800/950) | 42.11% (400) | 42.11% (400) | 14.53% (138) | 12 | **0** |
| **TFIB-META** | 800 | **100.00%** (800/800) | 31.25% (250) | 68.75% (550) | 0.00% (0) | 0 | **0** |

### Key Suite-Level Contrast (`n = 150` per suite unless noted)
- **Operational Twiddle Transient (`OP_TWIDDLE_TRANSIENT`):**
  - `BASELINE`: `0/150` local detection `[0.0%, 2.5%]` — relies 100% on outer FO (`133` FO rejections + `17` noise-absorbed valid decaps).
  - `TFIB-REF`: **`150/150` (`100.0%`, 95% CI `[97.5%, 100.0%]`)** local detection AND **`150/150` (`100.0%`)** autonomous `GENUINE_RECOVERY`.
  - `TFIB-META`: **`150/150` (`100.0%`, 95% CI `[97.5%, 100.0%]`)** detection -> **`150/150`** `SAFE_FAIL_STOP` (bijective tag mismatch; cannot reconstruct valid $\zeta$ locally).
- **Operational & Checker Persistent Faults (`OP_TWIDDLE_PERSISTENT`, `REF_TWIDDLE_PERSISTENT`, `META_TAG_PERSISTENT`, `CHECKER_LOGIC_PERSISTENT`):**
  - Both `TFIB-REF` and `TFIB-META` escalate **`100.0%`** to `SAFE_FAIL_STOP` (`K_rej` returned).
- **Common-Mode Failure Boundary (`SIMULTANEOUS_COMMON_MODE`):**
  - `BASELINE` & `TFIB-REF`: **`0/300` (`0.0%`)** local detection (proving Theorem 1 common-mode blindness), while outer FO re-encryption contained `275/300` (`91.67%`) and ML-KEM decoding slack absorbed `25/300` (`8.33%`) -> **`0/300` SDC**.
- **Decoding Slack Observation (`INEFFECTIVE_FAULT_VALID`):**
  - `42 / 450` (`9.33%`) locally blind transient twiddle corruptions landed exclusively in NTT stages 1–3 (`L1=26, L2=11, L3=5`; `33` inverse / `9` forward) within ML-KEM's $q/4$ decoding tolerance, preserving the valid shared secret. Stages 4–7 had `0` ineffective faults (`100%` FO rejection).
- **Controls (`n = 900`):**
  - `CLEAN_CONTROL` (`600`) + `SHAM_CONTROL` (`150`): **`0 / 750` false alarms** (`97.5%` CP upper bound: `0.4906%`).
  - `POSITIVE_SDC_CONTROL` (`150`): **`150 / 150` (`100.0%`)** synthetic SDC caught by verification harness.

---

## 3. Honest Limitations & Scientific Boundaries (Presentation Talking Points)

1. **Software-Simulated Fault Model:** Faults are injected via deterministic software hooks (`hook_mid_*` and checker perturbations), not physical heavy-ion beam radiation, electromagnetic fault injection (EMFI), or voltage glitching.
2. **Scoped Fault Loci:** Monitored invariants cover the 9,856 NTT/InvNTT butterfly operations across decapsulation and FO re-encryption; non-NTT stages (Keccak/SHA-3 sponges, CBD sampling, compression/decompression, polynomial pointwise multiply accumulators) rely on outer FO re-encryption rather than local butterfly monitors.
3. **Zero-SDC Statistical Interpretation:** Observing `0 / 2,400` unexpected SDC bounds true SDC probability below **`0.1536%` (1 in 651)** at `97.5%` one-sided confidence — it does **not** prove absolute zero hardware fault risk under unmodeled physical multi-bit attacks or common-mode KECCAK bypasses.
4. **Latency Overhead on Dual-Platform Provenance:** Historical M3 Pro benchmarks reported `+16.9%` overhead; our fresh `N = 60,000` Windows 11 x86_64 GCC 13.2.0 `-O3` benchmark shows `+242.14%` (`BASELINE`), **`+315.97%` (`TFIB-REF`)**, and **`+324.73%` (`TFIB-META`)** for C-hook-instrumented scalar reference decapsulation (`42.372 us -> 173.126 / 178.182 us`), with dynamic coverage tracking adding a separate `+38.017 us` when enabled. Target embedded 32-bit platforms (Cortex-M4, RISC-V RV32IM) remain future work.
5. **Independent Storage Assumption:** `TFIB-REF` and `TFIB-META` assume reference twiddle constants (`tfib_zetas_ref`) or bijective tags (`tfib_zetas_tag`) reside in storage that fails independently of operational twiddles; shared common-mode memory corruption still collapses local checks (`0/150` detection on `TFIB_REF`), requiring outer FO verification as defense-in-depth.

---

## 4. Key Takeaways for Slides

- **100% Butterfly Monitoring Empirically Verified:** `1,792` unique butterflies × `5–6` passes = `9,856` monitored operations per decapsulation.
- **Theorem 1 Closed Without Hardware Duplication:** `TFIB-REF` converts `0%` baseline twiddle detection into **`100%` detection & `100%` transient local recovery** using `256` static bytes.
- **Architectural Trade-Off Quantified:** `TFIB-REF` prioritizes availability (local self-healing recovery on operational twiddle upsets); `TFIB-META` prioritizes strict integrity containment (`100%` detection, fail-stop on operational twiddle corruption).
- **Defense-in-Depth Proven:** Dual-layer containment (`TFIB` local invariant + `FIPS 203 FO` re-encryption) achieved **`0 / 2,400` SDC** across an unbiased OS-CSPRNG randomized campaign.
