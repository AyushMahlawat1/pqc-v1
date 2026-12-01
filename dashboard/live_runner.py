"""
Safe Python subprocess runner for dashboard/live_demo_runner.exe.
Validates all CLI parameters against allowlists, enforces shell=False & timeouts,
stores outputs in isolated dashboard/live_runs/<run_id>/ directories, and never
touches historical datasets.
"""
from __future__ import annotations

import json
import re
import subprocess
import time
import uuid
from datetime import datetime
from pathlib import Path
from typing import Any, Dict, List, Optional

import pandas as pd


REPO_ROOT = Path(__file__).resolve().parent.parent
LIVE_EXE = REPO_ROOT / "dashboard" / "live_demo_runner.exe"
LIVE_RUNS_ROOT = REPO_ROOT / "dashboard" / "live_runs"

SUPPORTED_CONFIGS = ["BASELINE", "TFIB_REF", "TFIB_META", "ALL"]

SUPPORTED_SUITES_BY_CONFIG: Dict[str, List[str]] = {
    "BASELINE": [
        "CLEAN_CONTROL",
        "OP_TWIDDLE_TRANSIENT",
        "OP_TWIDDLE_PERSISTENT",
        "SIMULTANEOUS_COMMON_MODE",
        "CHECKER_LOGIC_TRANSIENT",
        "CHECKER_LOGIC_PERSISTENT",
    ],
    "TFIB_REF": [
        "CLEAN_CONTROL",
        "OP_TWIDDLE_TRANSIENT",
        "OP_TWIDDLE_PERSISTENT",
        "REF_TWIDDLE_TRANSIENT",
        "REF_TWIDDLE_PERSISTENT",
        "SIMULTANEOUS_COMMON_MODE",
        "CHECKER_LOGIC_TRANSIENT",
        "CHECKER_LOGIC_PERSISTENT",
    ],
    "TFIB_META": [
        "CLEAN_CONTROL",
        "OP_TWIDDLE_TRANSIENT",
        "OP_TWIDDLE_PERSISTENT",
        "META_TAG_TRANSIENT",
        "META_TAG_PERSISTENT",
        "CHECKER_LOGIC_TRANSIENT",
        "CHECKER_LOGIC_PERSISTENT",
    ],
    "ALL": [
        "CLEAN_CONTROL",
        "OP_TWIDDLE_TRANSIENT",
        "OP_TWIDDLE_PERSISTENT",
        "CHECKER_LOGIC_TRANSIENT",
        "CHECKER_LOGIC_PERSISTENT",
    ],
}

ALLOWED_TRIAL_COUNTS = [1, 10, 50, 100, 500]
ALLOWED_DIRECTIONS = ["RANDOM", "FORWARD", "INVERSE"]
ALLOWED_MODES = ["csprng", "deterministic"]
HEX64_RE = re.compile(r"^[0-9a-fA-F]{64}$")


def run_live_experiment(
    config: str,
    suite: str,
    trials: int,
    direction: str = "RANDOM",
    stage: int = 0,
    mode: str = "csprng",
    seed_hex: Optional[str] = None,
    timeout_s: int = 60,
) -> Dict[str, Any]:
    """Execute live_demo_runner.exe safely via subprocess with validated arguments."""
    if not LIVE_EXE.is_file():
        raise FileNotFoundError(
            f"Compiled runner not found at {LIVE_EXE}. Build it using dashboard/build_live_runner.bat."
        )
    if config not in SUPPORTED_CONFIGS:
        raise ValueError(f"Unsupported configuration: {config}")
    if suite not in SUPPORTED_SUITES_BY_CONFIG[config]:
        raise ValueError(f"Suite '{suite}' is not supported under configuration '{config}'")
    if trials not in ALLOWED_TRIAL_COUNTS:
        raise ValueError(f"Trial count must be one of {ALLOWED_TRIAL_COUNTS}, got {trials}")
    if direction not in ALLOWED_DIRECTIONS:
        raise ValueError(f"Direction must be one of {ALLOWED_DIRECTIONS}, got {direction}")
    if not (0 <= int(stage) <= 7):
        raise ValueError(f"Stage must be 0 (randomized) or 1..7, got {stage}")
    if mode not in ALLOWED_MODES:
        raise ValueError(f"Mode must be one of {ALLOWED_MODES}, got {mode}")

    if mode == "deterministic":
        seed_to_use = (seed_hex or "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef").strip()
        if not HEX64_RE.match(seed_to_use):
            raise ValueError("Deterministic seed must be exactly 64 hexadecimal characters.")
    else:
        seed_to_use = None

    run_id = f"run_{datetime.now().strftime('%Y%m%d_%H%M%S')}_{uuid.uuid4().hex[:6]}"
    run_dir = LIVE_RUNS_ROOT / run_id
    run_dir.mkdir(parents=True, exist_ok=True)

    out_csv = run_dir / "live_trials.csv"
    out_json = run_dir / "live_summary.json"

    cmd = [
        str(LIVE_EXE),
        "--config", config,
        "--suite", suite,
        "--trials", str(int(trials)),
        "--direction", direction,
        "--stage", str(int(stage)),
        "--mode", mode,
        "--out-csv", str(out_csv),
        "--out-json", str(out_json),
    ]
    if seed_to_use:
        cmd.extend(["--seed", seed_to_use])

    t0 = time.perf_counter()
    proc = subprocess.run(
        cmd,
        cwd=str(REPO_ROOT),
        shell=False,
        capture_output=True,
        text=True,
        timeout=timeout_s,
        check=False,
    )
    wall_s = time.perf_counter() - t0

    if proc.returncode != 0:
        raise RuntimeError(
            f"Live C runner failed (exit={proc.returncode}): {proc.stderr.strip() or proc.stdout.strip()}"
        )

    if not out_json.is_file() or not out_csv.is_file():
        raise RuntimeError("Live C runner completed without producing expected JSON/CSV artifacts.")

    summary = json.loads(out_json.read_text(encoding="utf-8"))
    trials_df = pd.read_csv(out_csv)

    return {
        "run_id": run_id,
        "run_dir": str(run_dir),
        "csv_path": str(out_csv),
        "json_path": str(out_json),
        "stdout": proc.stdout.strip(),
        "wall_seconds": wall_s,
        "summary": summary,
        "trials_df": trials_df,
    }


def list_recent_live_runs(limit: int = 10) -> List[Dict[str, Any]]:
    if not LIVE_RUNS_ROOT.exists():
        return []
    runs: List[Dict[str, Any]] = []
    for d in sorted(LIVE_RUNS_ROOT.iterdir(), reverse=True):
        if d.is_dir() and (d / "live_summary.json").is_file() and (d / "live_trials.csv").is_file():
            try:
                summary = json.loads((d / "live_summary.json").read_text(encoding="utf-8"))
                runs.append({"run_id": d.name, "run_dir": str(d), "summary": summary})
            except Exception:
                continue
        if len(runs) >= limit:
            break
    return runs
