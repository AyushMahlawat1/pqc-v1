# Benchmark Reproducibility Instructions

**Project:** Fault Resilience Analysis of Post-Quantum Cryptographic Implementations for Space Systems  
**Module:** Phase 2 — Benchmark Replication Guide  

---

## 1. Prerequisites

- **Host OS:** Windows 10/11 x86_64 (or Linux/macOS with equivalent GCC/Clang toolchain)
- **Compiler:** GCC >= 11.0 (verified on MinGW-w64 GCC 13.2.0)
- **Python:** Python >= 3.9 with `numpy` and `scipy`

---

## 2. Compilation Commands

From repository root:

```bash
# 1. Compile clean FIPS 203 object (clean namespace prefix)
gcc -O3 -std=c99 -I algorithms/source_ref/mlkem   -DMLK_CONFIG_NAMESPACE_PREFIX=mlkem768_clean   -DMLK_CONFIG_PARAMETER_SET=768   -c algorithms/source_ref/mlkem/mlkem_native.c   -o research_phase2_benchmark/mlkem768_clean.o

# 2. Compile decapsulation timing benchmark harness
gcc -O3 -Wall -Wextra -Werror -std=c99   -I research_phase1_coverage   -I tfib_implementation   -I algorithms/source_ref/mlkem   research_phase2_benchmark/bench_decap.c   research_phase2_benchmark/mlkem768_clean.o   reproduction_runs/run_20261110_213500/mlkem768_inst.o   research_phase1_coverage/coverage_tfib_core.c   research_phase1_coverage/coverage_tracker.c   tfib_implementation/tfib_ref.c   tfib_implementation/tfib_meta.c   tfib_implementation/tfib_hooks.c   -o research_phase2_benchmark/bench_decap.exe

# 3. Compile isolated NTT micro-benchmark harness
gcc -O3 -Wall -Wextra -Werror -std=c99   -I research_phase1_coverage   -I tfib_implementation   -I algorithms/source_ref/mlkem   research_phase2_benchmark/bench_isolated_ntt.c   research_phase2_benchmark/mlkem768_clean.o   reproduction_runs/run_20261110_213500/mlkem768_inst.o   research_phase1_coverage/coverage_tfib_core.c   research_phase1_coverage/coverage_tracker.c   tfib_implementation/tfib_ref.c   tfib_implementation/tfib_meta.c   tfib_implementation/tfib_hooks.c   -o research_phase2_benchmark/bench_isolated_ntt.exe
```

---

## 3. Automated Execution

To re-run the full 10,000 paired-trial campaign and re-generate all statistical outputs:

```bash
python research_phase2_benchmark/run_benchmark.py
```

---

## 4. Verification Checkpoints

1. **Cryptographic Validity:** Output shared secret must match expected for 100% of trials (`output_valid == 1` in all rows).
2. **Exact Sample Counts:** `timing_raw_decapsulation.csv` must have exactly 60,001 lines (1 header + 60,000 trials).
3. **Paired Integrity:** Each iteration number (0 to 9999) appears exactly once for each of the 6 configurations.
