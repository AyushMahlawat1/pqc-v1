# Phase 0: Repository Audit and Evidence Inventory

**Project:** Fault Resilience Analysis of Post-Quantum Cryptographic Implementations for Space Systems  
**Subsystem / Case Study:** Software-Level Fault Resilience for ML-KEM-768: Dual-Transform NTT Invariant Monitoring, Localized Register Rollback, and Containment  
**Evaluation Date:** November 10, 2026  
**Auditor / Researcher:** Antigravity AI Engineering & Research Assistant (Pair Programming with Ayush)  
**Target Repository:** `pqc-research-astra-sec`  
**Current Active Branch:** `space-resilience-framework` (HEAD Commit: `4a2c4eb`)  
**Manuscript Verdict Under Audit:** **READY WITH EXPLICIT LIMITATIONS** (Phase 2S Final Audit)

---

## 1. Executive Summary

This audit constitutes **Phase 0** of the ongoing research program on software-level fault resilience for post-quantum key encapsulation (NIST FIPS 203 ML-KEM-768). The goal of Phase 0 is to establish complete technical, architectural, and empirical traceability across the repository prior to undertaking any new experimental campaigns.

In accordance with academic research standards and the project's golden rules:
- **Zero code modification** of production cryptographic primitives was conducted.
- **Historical datasets** were strictly preserved without overwriting or deletion.
- **All numerical claims and statistical bounds** were independently verified from raw trial records.
- **Platform dependencies and environment limitations** were explicitly identified and documented.

---

## 2. Repository Scope and Document Inspection

The repository contains an extensive historical progression comprising over 400 research and audit reports, 29 manifest-locked evidence artifacts, and a dual-track codebase spanning low-level C99 cryptographic transforms and high-level aerospace DTN protocol simulations.

### 2.1 Inspection of Key Documents

| Document | Primary Focus & Findings | Authoritative Status |
|:---|:---|:---:|
| [`AYUSH.md`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/AYUSH.md) | Comprehensive technical handover handbook (418 lines). Outlines the four core hypotheses, 10-milestone manuscript revision history, dataset provenance registry, and strict scientific boundaries (what *not* to claim). | **Authoritative Handover Guide** |
| [`README.md`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/README.md) | Top-level repository overview describing the 7-layer aerospace protocol architecture (ASTRA-Sec), integrating FIPS 203 ML-KEM-768, FIPS 204 ML-DSA-65, BPv7 (RFC 9171), and BPSec (RFC 9172). | **Architecture Overview** |
| [`PROJECT_OVERVIEW.md`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/PROJECT_OVERVIEW.md) | Defines the three-level research taxonomy: Level A (permanent research title), Level B (ML-KEM-768 initial case study), and Level C (7 future work packages). | **Narrative & Strategic Frame** |
| [`RESEARCH_MASTER_INDEX.md`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/RESEARCH_MASTER_INDEX.md) | Master registry of paper tracks, source files, experiment harnesses, datasets, test vectors, and known unresolved contradictions. | **Master Evidence Registry** |
| [`paper/manuscript.md`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/paper/manuscript.md) | Authoritative academic working manuscript. Audited under Phase 2S; verified 16/16 citations with 0 broken references. States empirical performance (+16.9% latency overhead under `-O3`) and fault recovery results. | **Primary Publication Working File** |
| [`final_contribution_decision.md`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/final_contribution_decision.md) | Expert peer review and contribution validation confirming Option A (distinct, experimentally supported contribution) against closest prior art (Paul et al. ACM TECS 2026; Sarker et al. IEEE TCAD 2023). | **Peer Review & Novelty Basis** |
| [`tfib_implementation/`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/tfib_implementation/) | Core C99 implementation of Twiddle Factor Integrity Binding (TFIB v2), providing `tfib_ref` (dual-reference check) and `tfib_meta` (metadata-tag integrity verification). | **Authoritative Countermeasure Core** |
| [`tfib_experiments/`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/tfib_experiments/) | Experimental harnesses, PRF seed generation (`campaign_prf.h`), Phase 11 liboqs independent reference oracle, and 900-trial canonical campaign dataset (`phase2_step2c_trial_results.csv`). | **Authoritative Experimental Suite** |
| [`phase18_audit/`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/phase18_audit/) | 400 cleanroom production trial dataset (`raw_production_trials.csv`), standalone C reproducer (`production_reproducer.c`), and transform flow audit. | **Authoritative Production Evidence** |
| [`adversarial_audit/`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/adversarial_audit/) | Skeptical cryptographic audit evaluating shared-constant corruption, circular verifier blindness, and the reconciliation of historical trial denominators. | **Authoritative Adversarial Audit** |

---

## 3. Authoritative Identification Matrix

To eliminate confusion arising from historical phase artifacts, Table 3.1 designates the single authoritative source for each critical project asset:

### Table 3.1: Authoritative Project Assets

| Asset Category | Authoritative Item | File Path | Provenance & Validation |
|:---|:---|:---|:---|
| **Cryptographic Primitive** | NIST FIPS 203 ML-KEM-768 | [`algorithms/source_ref/mlkem/`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/algorithms/source_ref/mlkem/) | Clean baseline from `mlkem-native` (upstream commit `fc269bc2d106`). |
| **Fault Hooks & Invariants** | Dual-Transform Hooks & Invariant Checkers | [`algorithms/source_ref/mlkem_fault_hooks.c`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/algorithms/source_ref/mlkem_fault_hooks.c)<br>[`mlkem_fault_hooks.h`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/algorithms/source_ref/mlkem_fault_hooks.h) | Continuous monitoring of 9,856 butterflies, register rollback, and fail-stop flag escalation. |
| **TFIB Library** | Twiddle Factor Integrity Binding v2 | [`tfib_implementation/`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/tfib_implementation/) | `tfib_ref.c`, `tfib_meta.c`, `tfib_core.c`, `tfib_common.h`. Implements Strategies 1 & 2. |
| **Independent Oracle** | liboqs + TweetFIPS-202 Reference Oracle | [`tfib_experiments/phase11_oracle/`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/tfib_experiments/phase11_oracle/) | External ground-truth oracle for key derivation and SHAKE256 implicit rejection. |
| **Production Dataset** | 400 Cleanroom Production Trials | [`phase18_audit/raw_production_trials.csv`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/phase18_audit/raw_production_trials.csv) | SHA-256: `9d5ca2df...`. 100 clean, 100 transient (F4), 100 persistent (F5A), 100 zeroing (F5B). |
| **Canonical Dataset** | 900-Trial Step 2C-A Campaign | [`tfib_experiments/phase2_step2c_trial_results.csv`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/tfib_experiments/phase2_step2c_trial_results.csv) | SHA-256: `cff35149...`. Exactly 900 trials comparing BASELINE, TFIB-REF, and TFIB-META. |
| **Circular Verifier Dataset** | 600 Circular Blindness Trials | [`phase16_targeted_evidence_closure/h1_activation_audit.csv`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/phase16_targeted_evidence_closure/h1_activation_audit.csv) | SHA-256: `8684ed49...`. 591/600 false passes under unshielded live register consumption. |
| **Twiddle Pilot Dataset** | 16-Trial Active Twiddle Mutation Pilot | [`results/phase15q/trial_ledger.csv`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/results/phase15q/trial_ledger.csv) | SHA-256: `5cf48fb9...`. Proves Theorem 1 local blindness and 100% outer FO rejection. |
| **Timing Benchmark** | Decapsulation Latency Benchmarks | [`results/phase7i/processed/phase7i_e2e_results.json`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/results/phase7i/processed/phase7i_e2e_results.json) | $N=2{,}000$ warm decapsulations under `-O3` ($129.51\,\mu\text{s}$ vs $110.77\,\mu\text{s}$, $+16.9\%$). |
| **DMR Baseline Benchmark** | Unprotected Sequential DMR Latency | [`results/phase7h/processed/phase7h_timing_distribution.json`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/results/phase7h/processed/phase7h_timing_distribution.json) | $N=2{,}000$ iterations ($92.98\,\mu\text{s}$ vs $46.65\,\mu\text{s}$, $+99.33\%$). |
| **Authoritative Manuscript** | Academic Working Manuscript | [`paper/manuscript.md`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/paper/manuscript.md) | SHA-256: `bb6d138a463347153385c69a6e7f2bf133708cdb8738ba66a325e420d58e0b4d`. |
| **Evidence Manifest** | Handover Artifact Registry (29 Files) | [`docs/handover/reproducibility_manifest.json`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/docs/handover/reproducibility_manifest.json) | 100% match verified across all 29 SHA-256 cryptographic digests. |

---

## 4. Hash Verification of Authoritative Artifacts

All 29 files cataloged in `docs/handover/reproducibility_manifest.json` were programmatically re-hashed using SHA-256:
- **Total artifacts registered:** 29
- **Exact cryptographic matches:** 29 (100.0%)
- **Mismatches:** 0 (0.0%)
- **Missing files:** 0 (0.0%)

This confirms that the physical evidence base is intact, unmodified, and identical to the state audited at the conclusion of Phase 2S.

