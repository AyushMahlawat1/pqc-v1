# Research Gap Matrix and Technical Assessment

**Project:** Fault Resilience Analysis of Post-Quantum Cryptographic Implementations for Space Systems  
**Evaluation Scope:** Systematic Review of Known Contradictions, Open Questions, and Scientific Boundaries  
**Auditor:** Antigravity AI Engineering & Research Assistant (Pair Programming with Ayush)  
**Date of Audit:** November 10, 2026  

---

## 1. Executive Summary

This document systematically examines the seven primary technical issues and potential research gaps identified across historical project documentation (`RESEARCH_MASTER_INDEX.md`, `AYUSH.md`, `phase18_audit/`, and `adversarial_audit/`). Each issue is evaluated against empirical evidence, categorized into one of three definitive statuses, and provided with a clear technical remediation plan:

- **RESOLVED:** The issue is fully understood, supported by mathematical proofs, source code audits, or verified tests, with appropriate scientific framing established.
- **UNRESOLVED:** A genuine empirical or documentation discrepancy persists that requires explicit disclosure or dataset qualification.
- **REQUIRES NEW EXPERIMENTS:** An open scientific question requiring new experimental campaigns or platform ports to provide empirical evidence.

---

## 2. Research Gap Analysis Matrix

### Table 2.1: Systematic Research Gap Matrix

| # | Technical Issue / Question | Evidence & Audit Findings | Scientific Classification | Remediation & Action Plan |
|:---:|:---|:---|:---:|:---|
| **1** | **Apple M1 vs M3 Pro Benchmark Provenance** | Phase 7I latency logs (`phase7i_e2e_results.json`) record $+16.9\%$ overhead on Apple M3 Pro (12 CPU cores, Darwin 25.1.0, Clang 17.0.0). However, Phase 00, Phase 8, Phase 18, and `CHECKPOINT_README.md` state the repository development environment was an Apple M1 (T8103, 8 cores, Darwin 27.0.0). Per-iteration raw timings were not saved to disk. | **UNRESOLVED** *(Documentation & Provenance Gap)* | 1. Maintain explicit disclosure in manuscript Table 4 footnote 1 distinguishing historical M3 Pro benchmark logs from local M1 test environments.<br>2. Execute a fresh warm-stabilized latency benchmark on a dedicated machine with per-iteration timing records saved directly to disk. |
| **2** | **Verification of all 9,856 Monitored Butterflies** | Call-graph analysis (`transform_flow_audit.md`) proves that decapsulation executes exactly 11 transforms ($6 \times \text{Forward Cooley-Tukey} + 5 \times \text{Inverse Gentleman-Sande}$). Each transform executes 7 layers $\times$ 128 butterflies = 896 butterflies ($11 \times 896 = 9{,}856$). However, a dynamic runtime execution bitmask covering all 9,856 positions was not logged. | **RESOLVED ANALYTICALLY, REQUIRES VALIDATION EXPERIMENT** | 1. Mathematical count is exact and verified against loop bounds.<br>2. Implement an atomic 9,856-bit coverage bitmask harness to log 100% dynamic butterfly execution in a single test decapsulation. |
| **3** | **Gate B Semantic Validator Execution Status** | The Gate B validator (`validate_ledger.py`) was engineered for Phase 18 multi-fault campaigns. Its unit test runner (`test_validator.py`) passes 11/11 tests. However, it was never executed on a full-scale live production campaign ledger because production campaigns generated CSV ledgers rather than JSON Lines ledgers. | **RESOLVED AS DESIGN ARTIFACT** *(Requires Campaign Convergence)* | 1. The validator script is verified and functionally operational.<br>2. In future multi-fault campaigns, output ledgers in JSONL format with terminal `CAMPAIGN_SEAL` records to enable automated Gate B validation. |
| **4** | **Common-Mode Fault Model Limitations** | Local invariants suffer 0.0% detection when operational and reference twiddles are simultaneously corrupted (`SIMULTANEOUS_COMMON_MODE`), or when memory is corrupted prior to snapshotting. Circular verifiers fail in 98.5% of cases. Non-NTT operations (Keccak, polynomial rejection sampling) do not pass through butterflies. | **RESOLVED ARCHITECTURALLY** *(Boundaries Established)* | 1. Formalized as Theorem 1 (Twiddle Factor Blindness).<br>2. Delineated the two-tier containment model: local invariants handle datapath arithmetic, while downstream Fujisaki-Okamoto re-encryption comparison provides outer failsafe containment (147/147 caught). |
| **5** | **Independent Checker Assumptions** | Strategy 1 (TFIB-REF) assumes reference table `tfib_zetas_ref` resides in an isolated memory location uncorrupted by operational faults. Strategy 2 (TFIB-META) assumes precomputed tags and tag computation logic are uncorrupted. On shared COTS memory buses, physical upsets could theoretically alter both. | **RESOLVED** *(Architectural Trade-Off Formalized)* | 1. Frame TFIB-REF and TFIB-META as complementary trade-offs: TFIB-REF enables autonomous recovery from twiddle upsets; TFIB-META minimizes memory overhead with algebraic tags but escalates to safe fail-stop.<br>2. Delineate software fault injection from physical hardware isolation. |
| **6** | **Performance & Memory Overhead Boundaries** | Benchmarks demonstrate $+16.9\%$ latency overhead under `-O3` and 0 dynamic heap bytes on 64-bit Apple Silicon ARM64. However, dynamic stack frame growth (peak stack watermarking) was not instrumented, and embedded 32-bit platforms (ARM Cortex-M4, RISC-V RV32IM) were not evaluated. | **REQUIRES NEW EXPERIMENTS** *(Work Package 2)* | 1. Instrument dynamic stack allocation using memory watermarking (`0xAA` canary pattern).<br>2. Cross-compile monitored binaries to ARM Cortex-M4 (STM32F4) and RISC-V (QEMU/Spike) to measure cycle counts and memory footprints. |
| **7** | **Prior-Art Positioning & Novelty Claims** | Paul et al. (ACM TECS 2026) introduced Cooley-Tukey sum checking ($r_0 + r_1 \equiv 2u$) on FPGA. Without rigorous positioning, claims of inventing the sum invariant would be rejected. | **RESOLVED** *(Formal Decision Ratified)* | 1. Ratified Option A in `final_contribution_decision.md`.<br>2. Clearly distinguish contributions: first software implementation; decoupled GS inverse checks without division; localized register rollback ($100\%$ recovery); Theorem 1 blindness formalization; and circular verifier failure characterization. |

---

## 3. Deep-Dive Evaluations

### 3.1 Gap 1: Benchmark Machine Provenance

#### Forensic Evidence:
- `results/phase7i/processed/phase7i_e2e_results.json`:
  ```json
  "system_info": {
    "platform": "Darwin",
    "release": "25.1.0",
    "machine": "arm64",
    "cpu_model": "Apple M3 Pro",
    "cpu_cores": 12,
    "compiler": "Apple clang version 17.0.0"
  }
  ```
- `docs/phase-reports/phase-00-environment.md` & `CHECKPOINT_README.md`:
  ```text
  Darwin Kernel Version 27.0.0; root:xnu-13432.1.9~1/RELEASE_ARM64_T8103
  CPU Model: Apple M1 (8 cores: 4P + 4E)
  ```
- **Analysis:** Two separate physical machines were utilized during repository development: an Apple M3 Pro (used by Dhairya Jain for primary latency profiling in Phase 7I) and an Apple M1 (used for Phase 00, Phase 8, Phase 18, and handover validation). The raw per-iteration traces were not committed to Git, leaving only stdout summary records.
- **Verdict:** Unresolved documentation gap. Must be explicitly described as dual-environment provenance rather than claiming single-machine execution.

---

### 3.2 Gap 2: Dynamic Coverage of 9,856 Butterflies

#### Forensic Evidence:
- In FIPS 203 ML-KEM-768:
  - 1 decapsulation = 1 IND-CPA dec + 1 IND-CPA enc.
  - IND-CPA dec: 3 Forward transforms on $\mathbf{u}$ ($3 \times 896 = 2{,}688$) + 1 Inverse transform on $\hat{\mathbf{s}}^T\hat{\mathbf{u}}$ ($1 \times 896 = 896$).
  - IND-CPA enc: 3 Forward transforms on $\mathbf{r}$ ($3 \times 896 = 2{,}688$) + 3 Inverse transforms on candidate $\mathbf{u}'$ ($3 \times 896 = 2{,}688$) + 1 Inverse transform on candidate $v'$ ($1 \times 896 = 896$).
  - Total transforms = $3 + 1 + 3 + 3 + 1 = 11$ transforms.
  - Total butterflies = $11 \times 896 = 9{,}856$ butterflies.
- The loops in `mlk_ntt_butterfly_block` and `mlk_invntt_layer` run over deterministic, compile-time static bounds. There are no early exits or data-dependent branches.
- **Verdict:** Analytically resolved. Empirical dynamic validation requires an explicit 9,856-bit coverage logging harness.

---

### 3.3 Gap 4: Common-Mode Boundaries and Theorem 1

#### Forensic Evidence:
- Theorem 1 proves that local arithmetic invariants cannot detect twiddle factor corruption:
  $$\tilde{r}_0 + \tilde{r}_1 = (u + v\tilde{\zeta}) + (u - v\tilde{\zeta}) = 2u \pmod q$$
- In Phase 16 (`h1_activation_audit.csv`), circular verifiers reading faulted live outputs exhibited a **98.5% false-pass rate** ($591/600$).
- In Phase 2 Step 2C (`phase2_step2c_trial_results.csv`), simultaneous operational and reference twiddle mutation (`SIMULTANEOUS_COMMON_MODE`) exhibited **0% local detection** ($0/50$), but downstream FO re-encryption caught 49 of 50 trials (1 trial was an ineffective fault producing valid key).
- **Verdict:** Fully resolved architecturally. Local monitoring must always be paired with outer FO re-encryption.

---

## 4. Priority Ranking for Implementation Remediation

1. **High Priority (Immediate):** Instrument 9,856-bit runtime dynamic coverage bitmask in C to empirically verify 100% butterfly coverage in a single test pass.
2. **High Priority (Immediate):** Perform clean-room timing benchmark with persisted per-iteration sample arrays on documented hardware.
3. **Medium Priority (Short-Term):** Connect Gate B semantic validator to live multi-fault campaign runners.
4. **Medium Priority (Short-Term):** Instrument stack memory watermarking via debug canaries.
5. **Long-Term Roadmap:** Port monitored implementation to ARM Cortex-M4 and RISC-V platforms.

