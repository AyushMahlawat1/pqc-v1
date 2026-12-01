# ASTRA-SEC: Post-Quantum Fault Resilience Laboratory Dashboard

**Subtitle:** Fine-Grained Fault Detection, Bounded Recovery and Containment in ML-KEM-768

## Windows PowerShell Launch Commands

Run from the repository root (`pqc-research-astra-sec`):

```powershell
# 1. Build the live C cryptographic fault-injection executable (if needed)
cmd /c dashboard\build_live_runner.bat

# 2. Launch the Light-Mode Streamlit Dashboard
streamlit run dashboard/app.py
```

## Independent Live Runner CLI Tests (PowerShell)

```powershell
.\dashboard\live_demo_runner.exe --config TFIB_REF --suite CLEAN_CONTROL --trials 1
.\dashboard\live_demo_runner.exe --config TFIB_REF --suite OP_TWIDDLE_TRANSIENT --trials 1 --direction FORWARD --stage 2
.\dashboard\live_demo_runner.exe --config TFIB_META --suite OP_TWIDDLE_PERSISTENT --trials 1 --direction FORWARD --stage 3
.\dashboard\live_demo_runner.exe --config ALL --suite OP_TWIDDLE_TRANSIENT --trials 100
```

## Regenerate Light-Mode Presentation PNGs

```powershell
python dashboard/export_presentation_assets.py
```

All 6 charts are written to `dashboard/presentation_assets/`. See [`DEMO_GUIDE.md`](./DEMO_GUIDE.md) and [`LIVE_EXECUTION_VALIDATION.md`](./LIVE_EXECUTION_VALIDATION.md) for presentation steps and validation details.
