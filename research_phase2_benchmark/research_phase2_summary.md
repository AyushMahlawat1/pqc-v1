# Research Phase 2 Summary: Timing Benchmark and Provenance Establishment

**Project:** Fault Resilience Analysis of Post-Quantum Cryptographic Implementations for Space Systems  
**Protocol:** ASTRA-Sec: Post-Quantum End-to-End Secure Messaging and Delay-Tolerant Cryptographic Resilience for Space Networks  
**Case Study:** Software-Level Fault Resilience for ML-KEM-768: Dual-Transform NTT Invariant Monitoring, Localized Register Rollback, and Containment  
**Module:** Task 2 — Fresh, Reproducible Timing Benchmark  
**Date:** November 10, 2026  
**Status:** **COMPLETE & FULLY VALIDATED**  

---

## 1. Executive Findings

Task 2 executed a fresh, statistically rigorous timing campaign on the actual host hardware (`11th Gen Intel(R) Core(TM) i7-1165G7 @ 2.80GHz`, GCC 13.2.0, `-O3`), resolving **Gaps G1 and G6** from Phase 0:

1. **Resolution of Benchmark Provenance (Gap G1):**
   - The ambiguous historical `+16.9%` overhead figure (conflicted between M1 and M3 Pro) is replaced with an exact, platform-labeled, per-iteration archived dataset on Windows 11 x86_64.
   - Every individual measurement (60,000 decapsulations, 80,000 NTT transforms) is recorded in raw CSV with high-resolution monotonic timestamps.
2. **Operational Protection Overhead (Gap G6):**
   - **Baseline Monitored Decapsulation:** **+242.14%** (+99.823 us over clean reference).
   - **TFIB-REF Protection Overhead:** **+315.97%** (+130.754 us over clean reference, 95% CI: [312.96%, 318.98%]).
   - **TFIB-META Protection Overhead:** **+324.73%** (+135.810 us over clean reference, 95% CI: [317.77%, 331.68%]).
3. **Coverage Instrumentation vs. Protection Overhead:**
   - Active dynamic coverage tracking adds an extra **+38.017 us** (+21.96%).
   - In production flight software, coverage tracking is disabled, incurring only the +315.97% (REF) or +324.73% (META) protection cost.
4. **Cryptographic Equivalence:**
   - Output correctness was verified on 100% of all 60,000 decapsulations. Exactly **zero mismatches** occurred.

---

## 2. Evidence Artifacts Generated

```text
research_phase2_benchmark/
  ├── bench_decap.c                    — Decapsulation benchmark harness source
  ├── bench_decap.exe                  — Compiled decapsulation binary
  ├── bench_isolated_ntt.c             — Isolated NTT micro-benchmark source
  ├── bench_isolated_ntt.exe           — Compiled isolated NTT binary
  ├── mlkem768_clean.o                 — Pure uninstrumented FIPS 203 reference object
  ├── run_benchmark.py                 — Master orchestrator and statistical engine
  ├── timing_raw_decapsulation.csv     — 60,001 lines (10,000 paired trials x 6 configs)
  ├── timing_raw_isolated_ntt.csv      — 80,001 lines (10,000 paired trials x 8 transforms)
  ├── timing_aggregated_results.csv    — Machine-readable summary statistics with 95% CIs
  ├── platform_provenance.md           — Hardware/OS/compiler environment documentation
  ├── statistical_analysis.md          — In-depth distributional & paired difference analysis
  ├── reproducibility_instructions.md  — Complete replication instructions
  └── research_phase2_summary.md       — This executive summary
```

---
*Task 2 is complete. Proceed to Task 3 upon user instruction.*
