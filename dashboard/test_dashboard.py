#!/usr/bin/env python3
"""Headless Streamlit AppTest verifying Light Mode UI, all 4 Live Presets, Custom/Compare runs, and Backup Replay."""
import sys
from pathlib import Path
from streamlit.testing.v1 import AppTest

def main():
    app_path = str(Path(__file__).resolve().parent / "app.py")
    at = AppTest.from_file(app_path, default_timeout=45)
    at.run()
    assert not at.exception, f"Initial render exception: {at.exception}"
    init_charts = len(at.get("plotly_chart"))
    print(f"Initial render OK: tabs={len(at.tabs)}, plotly_charts={init_charts}")

    # Click DEMO 1, DEMO 2, DEMO 3, DEMO 4, Run Experiment, Compare All
    for idx in range(6):
        at.button[idx].click().run()
        assert not at.exception, f"Button {idx} raised exception: {at.exception}"

    live_charts = len(at.get("plotly_chart"))
    print(f"All 6 Live buttons clicked cleanly: plotly_charts={live_charts}")
    assert live_charts >= init_charts + 2, "Expected dynamic live charts to render!"

    # Switch to Recorded Dataset Replay Backup mode
    at.radio[0].set_value("Recorded Dataset Replay (Phase 3 Archive Backup)").run()
    assert not at.exception, f"Replay backup mode exception: {at.exception}"
    print("Recorded Dataset Replay backup mode PASS!")

    # Verify dataset integrity
    sys.path.insert(0, str(Path(__file__).resolve().parent.parent))
    from dashboard.data_loader import verify_artifact_integrity
    integ = verify_artifact_integrity()
    assert integ["baseline_match"] == integ["baseline_total"] and not integ["baseline_mismatches"]
    assert integ["manifest_match"] == integ["manifest_total"] and not integ["manifest_mismatches"]
    print(f"Integrity check PASS: baseline={integ['baseline_match']}/{integ['baseline_total']}, manifest={integ['manifest_match']}/{integ['manifest_total']}")


if __name__ == "__main__":
    main()
