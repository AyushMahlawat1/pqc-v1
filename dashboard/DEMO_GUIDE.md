# ASTRA-SEC Presentation Demo Guide

**Application:** ASTRA-SEC — Post-Quantum Fault Resilience Laboratory  
**Target Environment:** Windows 11 x86_64, GCC 13.2.0 (`-O3`), Python 3.12 + Streamlit

---

## 1. Pre-Presentation Launch Commands (PowerShell)

Run from the repository root (`pqc-research-astra-sec`):

```powershell
# Optional: rebuild the live C executable cleanly
cmd /c dashboard\build_live_runner.bat

# Launch the Light-Mode Research Dashboard
streamlit run dashboard/app.py
```

### Independent CLI Verification Commands (PowerShell)

Test each of the 4 demonstration modes directly against `dashboard\live_demo_runner.exe`:

```powershell
# Mode 1: Clean ML-KEM-768 execution (no faults, oracle verification)
.\dashboard\live_demo_runner.exe --config TFIB_REF --suite CLEAN_CONTROL --trials 1 --out-csv dashboard/live_runs/cli_demo1.csv --out-json dashboard/live_runs/cli_demo1.json

# Mode 2: Transient operational twiddle fault -> TFIB-REF genuine recovery
.\dashboard\live_demo_runner.exe --config TFIB_REF --suite OP_TWIDDLE_TRANSIENT --trials 1 --direction FORWARD --stage 2 --out-csv dashboard/live_runs/cli_demo2.csv --out-json dashboard/live_runs/cli_demo2.json

# Mode 3: Persistent operational twiddle fault -> TFIB-META safe fail-stop
.\dashboard\live_demo_runner.exe --config TFIB_META --suite OP_TWIDDLE_PERSISTENT --trials 1 --direction FORWARD --stage 3 --out-csv dashboard/live_runs/cli_demo3.csv --out-json dashboard/live_runs/cli_demo3.json

# Mode 4: Matched comparative batch (100 paired trials/config = 300 total)
.\dashboard\live_demo_runner.exe --config ALL --suite OP_TWIDDLE_TRANSIENT --trials 100 --out-csv dashboard/live_runs/cli_demo4.csv --out-json dashboard/live_runs/cli_demo4.json
```

---

## 2. Recommended Live Sequence for Tomorrow's Presentation

1. **Tab 1 (`Research Overview`):** Walk through the 12 live-verified headline metrics (`3,300` randomized trials, `0/2,400` unexpected SDC, `100%` butterfly monitoring coverage) and the 2-tier architecture diagram (`TFIB L4` + `FO L3`).
2. **Tab 2 (`Interactive Fault Laboratory` — Live Mode):**
   - Click **DEMO 1: Clean ML-KEM Execution** — show `9,856` monitored butterflies, `0` faults, `CLEAN_SUCCESS`, valid shared secret match (`0x5A5A5A5A`), and microsecond timing.
   - Click **DEMO 2: Transient Fault -> Recovery** — show `TFIB-REF` detecting the flipped operational twiddle (`orig_val` vs `faulted_val`), restoring from `tfib_zetas_ref` (`ref_val == orig_val`), and recovering the exact valid shared secret (`GENUINE_RECOVERY`).
   - Click **DEMO 3: Persistent Fault -> Fail-Stop** — show `TFIB-META` rejecting persistent operational twiddle corruption (`0xFFFFFFFF`), purging invalid plaintext, and falling back to FIPS 203 canonical implicit rejection (`SAFE_FAIL_STOP`, `0` SDC).
   - Click **DEMO 4: Live Comparative Batch (300 Trials)** — show `BASELINE` (`0%` local detection, caught by FO/noise tolerance), `TFIB-REF` (`100%` detection & recovery), and `TFIB-META` (`100%` detection & fail-stop) updating dynamically in real time.
3. **Tab 3 (`NTT Coverage Analysis`):** Show `1,792` unique ops vs `9,856` total executions and the `0%` unmonitored negative control.
4. **Tab 4 (`Randomized Campaign Analytics`):** Switch to **Matched Fault Categories (`n=500/arm`)** to present fair head-to-head detection/recovery rates with 95% Wilson CIs.
5. **Tab 5 (`Performance Benchmark`):** Present clean (`42.372 us`) vs `TFIB-REF` (`173.126 us`) vs `TFIB-META` (`178.182 us`) latency and explain Coverage Instrumentation overhead isolation (`+38.017 us`).
6. **Tab 6 (`Research Validation`):** Emphasize live SHA-256 integrity (`32/32` & `29/29`), Clopper–Pearson zero-SDC upper bound (`0.1536%`), and software vs. physical hardware fault-injection scope boundaries.
