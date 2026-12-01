# Live Execution Validation Report

**Date:** 2026-12-01  
**Target Binary:** [`dashboard/live_demo_runner.exe`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/dashboard/live_demo_runner.exe)  
**Host Environment:** Windows 11 Enterprise (`x86_64`), GCC 13.2.0 (`-O3 -Wall -Wextra -Werror -std=c99`)

---

## 1. CLI Capability Inspection of `randomized_campaign_runner.c`

Inspection of [`randomized_campaign_runner.c`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/research_phase3_randomized/randomized_campaign_runner.c) confirmed it accepts only campaign-wide batch flags:
- `--pilot` (fixed 100-trial multi-suite schedule)
- `--full` (fixed 3,300-trial multi-suite schedule)
- `--output <path>`, `--checkpoint <path>`, `--resume <path>`, `--stop-after <K>`, `--deterministic <seed>`, `--campaign-id <id>`

Because `randomized_campaign_runner.exe` does **not** expose individual configuration, fault-suite, NTT direction/stage, or single-trial live event tracing flags, a dedicated lightweight wrapper [`live_demo_runner.c`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/dashboard/live_demo_runner.c) was created linking directly to the exact same validated C objects:
- Clean Oracle: `mlkem768_clean.o` + `fips202_ref.c`
- Monitored DUT: `mlkem768_inst.o`
- Countermeasures & Bridge: `tfib_ref.c`, `tfib_meta.c`, `phase3_tfib_bridge.c`
- CSPRNG: `csprng_adapter.c` (`BCryptGenRandom` + `SHAKE-256`)

---

## 2. Verified Live Test Matrix

All 4 live demonstration modes compiled cleanly under `-Werror` and were verified via [`live_runner.py`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/dashboard/live_runner.py) (`shell=False`):

| Test Mode | Arguments | Observed C Output Summary | Status |
| :--- | :--- | :--- | :---: |
| **DEMO 1: Clean Execution** | `--config TFIB_REF --suite CLEAN_CONTROL --trials 1` | `9,856` butterflies monitored; `trigger_count=0`, `mismatch_count=0`, `ss_match_valid=true`, `status=0x5A5A5A5A`, `outcome=CLEAN_SUCCESS` | **PASS** |
| **DEMO 2: Transient Fault Recovery** | `--config TFIB_REF --suite OP_TWIDDLE_TRANSIENT --trials 1 --direction FORWARD --stage 2` | `fault_activated=true`; `orig_val=-1517`, `faulted_val=-9709`, `ref_val=-1517`; `mismatch=1`, `recovered=1`, `ss_match_valid=true`, `outcome=GENUINE_RECOVERY` | **PASS** |
| **DEMO 3: Persistent Fail-Stop** | `--config TFIB_META --suite OP_TWIDDLE_PERSISTENT --trials 1 --direction FORWARD --stage 3` | `fault_activated=true`; `mismatch=6`, `persistent_fail=6`, `ss_match_rej=true`, `status=0xFFFFFFFF`, `outcome=SAFE_FAIL_STOP` | **PASS** |
| **DEMO 4: Live Comparative Batch** | `--config ALL --suite OP_TWIDDLE_TRANSIENT --trials 100` | `300` paired trials: `BASELINE` (`0/100` det, `91` FO, `9` noise-slack), `TFIB_REF` (`100/100` det & recovery), `TFIB_META` (`100/100` det & safe fail-stop); **`0` SDC** | **PASS** |

---

## 3. UI & Integrity Validation

- **Light Mode & Interactive UI:** Verified via Streamlit headless `AppTest` across all `6` tabs, `11+` Plotly charts, all `4` Live Demo preset buttons, custom `Run Experiment`, `Compare All Configurations`, and `Recorded Dataset Replay` backup mode (`0` exceptions, `0` deprecation warnings).
- **Historical & Phase 1/2 Data Integrity:** Live SHA-256 verification confirmed **`32 / 32`** baseline/Phase 1/Phase 2 files and **`29 / 29`** handover manifest artifacts unchanged (`0` mismatches).
- **Secret Redaction:** `live_demo_runner.c` zeroes keypair, ciphertext, seed, and shared-secret stack buffers and emits only boolean oracle comparison flags (`ss_match_valid`, `ss_match_rej`, `sdc`).

---

## 4. Remaining Limitations

1. **Software Fault Model:** Controlled bit flips and comparator flips are injected via compiled C instrumentation hooks, not physical radiation/EMFI hardware.
2. **Paired Suite Scope in `Compare All`:** `REF_TWIDDLE_*`, `META_TAG_*`, and `SIMULTANEOUS_COMMON_MODE` are restricted to compatible single-arm runs; `Compare All` evaluates only shared categories (`CLEAN_CONTROL`, `OP_TWIDDLE_*`, `CHECKER_LOGIC_*`) under matched CSPRNG inputs.
3. **Host Platform Provenance:** Live runs execute on the Windows 11 x86_64 host CPU (`GCC 13.2.0 -O3`); embedded MCU cycle counts (ARM Cortex-M4, RISC-V) are out of scope for live x86 execution.
