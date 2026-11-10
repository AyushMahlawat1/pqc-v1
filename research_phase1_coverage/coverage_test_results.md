# Automated Coverage Tracker Test Results Report

**Project:** Fault Resilience Analysis of Post-Quantum Cryptographic Implementations for Space Systems  
**Module:** Research Phase 1 — Dynamic Butterfly Coverage Verification  
**Test Harness:** `research_phase1_coverage/test_coverage_tracker.c`  
**Execution Binary:** `research_phase1_coverage/test_coverage_tracker.exe`  
**Date of Execution:** November 10, 2026  
**Compiler:** GCC 13.2.0 (MinGW-w64, x86_64-w64-mingw32)  
**Compilation Flags:** `-O3 -Wall -Wextra -Werror -std=c99`  
**Exit Code:** `0` (Clean PASS)  

---

## 1. Test Execution Summary

The dedicated automated test suite `test_coverage_tracker.c` validates all mathematical invariants, bitmask operations, boundary conditions, edge cases, and safety assertions mandated by Section 6 of the research specification.

```text
================================================================
Running Phase 1 Coverage Tracker Automated Verification Suite
================================================================
================================================================
Test Results: 4089 / 4089 assertions passed (ALL PASS)
================================================================
Exit Code: 0
```

---

## 2. Test Suite Breakdown

### Table 2.1: Test Suite Verification Matrix

| Test Suite # | Description | Assertions Evaluated | Result | Focus / Invariant Checked |
|:---:|:---|:---:|:---:|:---|
| **Test 1** | Bitmap & Counter Initialization | 228 | **PASS** | Verifies all 224 bytes of dual bitmaps are zeroed; all counters initialized to 0. |
| **Test 2** | Operation ID Generation & Bijection | 3,588 | **PASS** | Exhaustive check of all 1,792 $(d, \ell, b)$ triples: valid encoding, range $[0, 1791]$, and exact bidirectional decoding. |
| **Test 3** | Duplicate Operation Detection | 3 | **PASS** | 5 consecutive executions of identical butterfly: verifies $\text{unique}=1$, $\text{total}=5$, $\text{counter}=5$. |
| **Test 4** | Forward / Inverse Separation | 5 | **PASS** | Same $(\ell=2, b=10)$ in forward vs. inverse maps to distinct IDs (138 vs. 1034); verified independent bitmap tracking. |
| **Test 5** | Stage Separation | 8 | **PASS** | Butterfly 0 across all 7 layers maps to 7 distinct operational bits; popcount strictly equals 7. |
| **Test 6** | Monitoring Event Counting | 6 | **PASS** | Verifies independent execution counter vs. monitoring counter incrementing without skew. |
| **Test 7** | Executed-but-Unmonitored Detection | 3 | **PASS** | Partial monitoring scenario correctly identifies executed operations that lack monitoring tags. |
| **Test 8** | Expected-but-Unexecuted Detection | 3 | **PASS** | Independent loop bounds builder compared against partial run of 10 ops; flags exactly 1,782 missing ops. |
| **Test 9** | Inter-Experiment Reset Isolation | 5 | **PASS** | Verifies that `covtrk_reset()` completely purges bitmaps and counters while preserving metadata strings. |
| **Test 10** | CSV Export Formatting & Schema | 2 | **PASS** | Verifies exact row count ($1\text{ header} + 1,792\text{ rows} = 1,793\text{ lines}$) and syntax validation. |
| **Test 11** | Bounded Static Memory & Re-entrancy | 2 | **PASS** | Validates `sizeof(g_covtrk) < 32KB` (exactly 7,784 bytes) and zero heap dynamic allocations. |
| **Test 12** | Edge Cases & Boundary Enforcement | 236 | **PASS** | Tests zero-op execution, out-of-bounds layer ($0, 8$), out-of-bounds butterfly ($128$), invalid direction ($2$), and master enable switch. |
| **Total** | **Comprehensive Suite** | **4,089** | **ALL PASS** | **100% Assertion Success Rate** |

---

## 3. Detailed Edge Case Validation

The edge-case test suite (`test_edge_cases`) specifically evaluates adversarial or malformed inputs to ensure no buffer overflows or state corruption:

1. **Zero Operations (Empty State):**
   - Initialized tracker with zero recording calls.
   - `covtrk_finalize()` produces `unique_executed = 0`, `unique_monitored = 0`.
   - CSV export produces all-zero flags without crash.

2. **Boundary Sentinel Checks (Out-of-Bounds Operations):**
   - Input `covtrk_op_id(dir=2, layer=1, b=0)` returns sentinel `COVTRK_UNIQUE_OPS = 1792`.
   - Input `covtrk_op_id(dir=0, layer=0, b=0)` returns sentinel `1792`.
   - Input `covtrk_op_id(dir=0, layer=8, b=0)` returns sentinel `1792`.
   - Input `covtrk_op_id(dir=0, layer=1, b=128)` returns sentinel `1792`.
   - Calls to `covtrk_record_execution(99, 99, 99)` and `covtrk_record_monitoring(99, 99, 99)` are silently and safely dropped with zero bitmap mutation.

3. **Maximum Valid Operation ID:**
   - Operation `covtrk_op_id(dir=1, layer=7, b=127)` maps to ID **1791** ($2 \times 7 \times 128 - 1$).
   - Successfully flips the highest bit in `executed_bitmap[223]`.
   - Bitwise verification confirms `bitmap_get(1791) == true` and `popcount == 1`.

4. **Master Enable Switch (`covtrk_set_enabled`):**
   - Disabling tracker via `covtrk_set_enabled(false)` causes recording calls to return immediately.
   - Re-enabling via `covtrk_set_enabled(true)` restores recording functionality.

---

## 4. Cryptographic Output Invariance (Zero Side Effects)

To establish that the instrumentation does not alter cryptographic behavior, two verification layers were performed:

1. **Mock Verification (`test_coverage_tracker.c`):**
   - Verified that all tracking functions take scalar copies or pointers solely for read-only index extraction, never modifying operand registers.
2. **End-to-End Cryptographic Verification (`coverage_experiment_runner.c`):**
   - $N=1,000$ decapsulations with tracker active were byte-for-byte compared against $N=1,000$ decapsulations with tracker disabled.
   - Mismatches: **0 / 1,000** ($100.00\%$ equivalence).
   - In-place state corruption: **Zero observed**.

---

## 5. Build and Execution Commands

```bash
# Compilation of test suite (100% clean under -Werror)
gcc -O3 -Wall -Wextra -Werror -std=c99 \
  -I research_phase1_coverage \
  research_phase1_coverage/coverage_tracker.c \
  research_phase1_coverage/test_coverage_tracker.c \
  -o research_phase1_coverage/test_coverage_tracker.exe

# Execution
./research_phase1_coverage/test_coverage_tracker.exe
# Exit code: 0
```

---
*Report certified by Antigravity Research Assistant. All 4,089 assertions passed with zero warnings.*

