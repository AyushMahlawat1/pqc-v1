"""
Dynamic dataset loader and statistical verifier for ASTRA-SEC Dashboard.
All metrics are recalculated directly from verified CSV files and manifests;
no headline numbers are hardcoded.
"""
from __future__ import annotations

import hashlib
import json
import math
from pathlib import Path
from typing import Any, Dict, List, Tuple

import numpy as np
import pandas as pd


REPO_ROOT = Path(__file__).resolve().parent.parent


def wilson_ci(k: int, n: int, z: float = 1.959963984540054) -> Tuple[float, float, float]:
    """Return (proportion, lower_95, upper_95) using Wilson score interval."""
    if n <= 0:
        return 0.0, 0.0, 0.0
    p = k / n
    denom = 1.0 + (z * z) / n
    center = (p + (z * z) / (2.0 * n)) / denom
    half = (z * math.sqrt((p * (1.0 - p)) / n + (z * z) / (4.0 * n * n))) / denom
    return p, max(0.0, center - half), min(1.0, center + half)


def clopper_pearson_zero_upper(n: int, alpha: float = 0.025) -> float:
    """Exact one-sided (1 - alpha) upper bound when k = 0 out of n trials."""
    if n <= 0:
        return 1.0
    return 1.0 - (alpha ** (1.0 / n))


def load_phase1_data() -> Dict[str, Any]:
    cov_summary = pd.read_csv(REPO_ROOT / "research_phase1_coverage" / "coverage_summary.csv")
    cov_results = pd.read_csv(REPO_ROOT / "research_phase1_coverage" / "coverage_results.csv")
    monitored = cov_summary[cov_summary["experiment_id"] != "EXP_CONTROL_UNMONITORED"]
    unmonitored = cov_summary[cov_summary["experiment_id"] == "EXP_CONTROL_UNMONITORED"].iloc[0]

    # Pick EXP_B_TFIB_REF as canonical monitored run for heatmaps (all 12 monitored runs match 100%)
    ref_grid = cov_results[cov_results["experiment_id"] == "EXP_B_TFIB_REF"].copy()

    return {
        "summary": cov_summary,
        "results": cov_results,
        "ref_grid": ref_grid,
        "monitored_exp_count": int(len(monitored)),
        "monitoring_coverage_pct": float(monitored["monitoring_coverage_pct"].mean()),
        "total_exec_events": int(monitored["total_exec_events"].iloc[0]),
        "total_monitor_events": int(monitored["total_monitor_events"].iloc[0]),
        "forward_exec_events": int(monitored["forward_exec_events"].iloc[0]),
        "inverse_exec_events": int(monitored["inverse_exec_events"].iloc[0]),
        "unique_ops": int(monitored["unique_executed"].iloc[0]),
        "duplicate_events": int(monitored["total_duplicate_events"].iloc[0]),
        "unmonitored_exec": int(unmonitored["unique_executed"]),
        "unmonitored_mon": int(unmonitored["unique_monitored"]),
        "unmonitored_pct": float(unmonitored["monitoring_coverage_pct"]),
    }


def load_phase2_data() -> Dict[str, Any]:
    decap_raw = pd.read_csv(REPO_ROOT / "research_phase2_benchmark" / "timing_raw_decapsulation.csv")
    iso_raw = pd.read_csv(REPO_ROOT / "research_phase2_benchmark" / "timing_raw_isolated_ntt.csv")
    agg_csv = pd.read_csv(REPO_ROOT / "research_phase2_benchmark" / "timing_aggregated_results.csv")

    decap_raw["latency_us"] = decap_raw["latency_ns"] / 1000.0
    iso_raw["latency_us"] = iso_raw["latency_ns"] / 1000.0

    piv = decap_raw.pivot(index="iteration", columns="config_name", values="latency_ns")
    clean_ns = piv["CLEAN_UNPROTECTED"]
    clean_mean_ns = float(clean_ns.mean())

    order = [
        "CLEAN_UNPROTECTED",
        "BASELINE_MONITORED",
        "TFIB_REF_MONITORED",
        "TFIB_META_MONITORED",
        "TFIB_REF_WITH_COVERAGE",
        "TFIB_META_WITH_COVERAGE",
    ]
    rows: List[Dict[str, Any]] = []
    for cfg in order:
        vals_ns = piv[cfg]
        vals_us = vals_ns / 1000.0
        mean_us = float(vals_us.mean())
        std_us = float(vals_us.std(ddof=1))
        n = int(len(vals_us))
        ci_half = 1.959963984540054 * std_us / math.sqrt(n)
        med_us = float(vals_us.median())
        q75, q25 = np.percentile(vals_us, [75, 25])
        p95_us = float(np.percentile(vals_us, 95))
        p99_us = float(np.percentile(vals_us, 99))

        ratio_of_means_pct = (float(vals_ns.mean()) / clean_mean_ns - 1.0) * 100.0
        paired_ratios = (vals_ns / clean_ns - 1.0) * 100.0
        mean_paired_ratio_pct = float(paired_ratios.mean())
        paired_ratio_ci = 1.959963984540054 * float(paired_ratios.std(ddof=1)) / math.sqrt(n)
        paired_delta_us = float((vals_ns - clean_ns).mean() / 1000.0)

        rows.append(
            {
                "config_name": cfg,
                "n": n,
                "mean_us": mean_us,
                "ci95_lo_us": mean_us - ci_half,
                "ci95_hi_us": mean_us + ci_half,
                "median_us": med_us,
                "std_us": std_us,
                "iqr_us": float(q75 - q25),
                "min_us": float(vals_us.min()),
                "max_us": float(vals_us.max()),
                "p95_us": p95_us,
                "p99_us": p99_us,
                "paired_delta_us": paired_delta_us,
                "ratio_of_means_pct": ratio_of_means_pct,
                "mean_paired_ratio_pct": mean_paired_ratio_pct,
                "paired_ratio_ci95_lo": mean_paired_ratio_pct - paired_ratio_ci,
                "paired_ratio_ci95_hi": mean_paired_ratio_pct + paired_ratio_ci,
            }
        )

    recalc_df = pd.DataFrame(rows)
    cov_delta_ref_us = float((piv["TFIB_REF_WITH_COVERAGE"].mean() - piv["TFIB_REF_MONITORED"].mean()) / 1000.0)
    cov_delta_meta_us = float((piv["TFIB_META_WITH_COVERAGE"].mean() - piv["TFIB_META_MONITORED"].mean()) / 1000.0)

    return {
        "decap_raw": decap_raw,
        "iso_raw": iso_raw,
        "agg_csv": agg_csv,
        "recalc": recalc_df,
        "total_measurements": int(len(decap_raw) + len(iso_raw)),
        "decap_measurements": int(len(decap_raw)),
        "iso_measurements": int(len(iso_raw)),
        "valid_outputs": int((decap_raw["output_valid"] == 1).sum()),
        "cov_delta_ref_us": cov_delta_ref_us,
        "cov_delta_meta_us": cov_delta_meta_us,
    }


def load_phase3_data() -> Dict[str, Any]:
    trials = pd.read_csv(REPO_ROOT / "research_phase3_randomized" / "randomized_trial_results.csv")
    summary = pd.read_csv(REPO_ROOT / "research_phase3_randomized" / "campaign_summary.csv")
    pilot = pd.read_csv(REPO_ROOT / "research_phase3_randomized" / "pilot_trial_results.csv")

    active = trials[~trials["fault_suite"].isin(["CLEAN_CONTROL", "SHAM_CONTROL", "POSITIVE_SDC_CONTROL"])].copy()
    clean_ctrl = trials[trials["fault_suite"] == "CLEAN_CONTROL"].copy()
    sham_ctrl = trials[trials["fault_suite"] == "SHAM_CONTROL"].copy()
    zero_ctrl = trials[trials["fault_suite"].isin(["CLEAN_CONTROL", "SHAM_CONTROL"])].copy()
    pos_ctrl = trials[trials["fault_suite"] == "POSITIVE_SDC_CONTROL"].copy()

    arm_rows: List[Dict[str, Any]] = []
    for arm in ["BASELINE", "TFIB_REF", "TFIB_META"]:
        sub = active[active["configuration"] == arm]
        n = int(len(sub))
        det = int(sub["monitor_detected"].sum())
        rec = int((sub["outcome_class"] == "GENUINE_RECOVERY").sum())
        fs = int((sub["outcome_class"] == "SAFE_FAIL_STOP").sum())
        fo = int((sub["outcome_class"] == "LOCAL_BLIND_FO_CONTAINED").sum())
        ine = int((sub["outcome_class"] == "INEFFECTIVE_FAULT_VALID").sum())
        sdc = int((sub["outcome_class"] == "SILENT_DATA_CORRUPTION").sum())
        det_p, det_lo, det_hi = wilson_ci(det, n)
        rec_p, rec_lo, rec_hi = wilson_ci(rec, n)
        fs_p, fs_lo, fs_hi = wilson_ci(fs, n)
        fo_p, fo_lo, fo_hi = wilson_ci(fo, n)
        arm_rows.append(
            {
                "configuration": arm,
                "active_n": n,
                "total_n": int((trials["configuration"] == arm).sum()),
                "detected": det,
                "det_pct": det_p * 100.0,
                "det_lo": det_lo * 100.0,
                "det_hi": det_hi * 100.0,
                "genuine_recovery": rec,
                "rec_pct": rec_p * 100.0,
                "rec_lo": rec_lo * 100.0,
                "rec_hi": rec_hi * 100.0,
                "safe_fail_stop": fs,
                "fs_pct": fs_p * 100.0,
                "fs_lo": fs_lo * 100.0,
                "fs_hi": fs_hi * 100.0,
                "fo_contained": fo,
                "fo_pct": fo_p * 100.0,
                "fo_lo": fo_lo * 100.0,
                "fo_hi": fo_hi * 100.0,
                "ineffective_valid": ine,
                "sdc": sdc,
            }
        )
    arm_df = pd.DataFrame(arm_rows)

    # Matched fault categories (evaluated symmetrically across all 3 monitored arms)
    matched_suites = [
        "OP_TWIDDLE_TRANSIENT",
        "OP_TWIDDLE_PERSISTENT",
        "CHECKER_LOGIC_TRANSIENT",
        "CHECKER_LOGIC_PERSISTENT",
    ]
    matched_df = active[active["fault_suite"].isin(matched_suites)].copy()

    false_alarms = int(((zero_ctrl["monitor_detected"] == 1) | (zero_ctrl["outcome_class"] != "CLEAN_SUCCESS")).sum())
    pos_caught = int((pos_ctrl["outcome_class"] == "HARNESS_SDC_DETECTED").sum())
    unexpected_sdc = int((active["outcome_class"] == "SILENT_DATA_CORRUPTION").sum())

    return {
        "trials": trials,
        "summary": summary,
        "pilot": pilot,
        "active": active,
        "matched": matched_df,
        "arm_summary": arm_df,
        "total_trials": int(len(trials)),
        "unique_trial_ids": int(trials["trial_id"].nunique()),
        "active_trials": int(len(active)),
        "clean_ctrl_n": int(len(clean_ctrl)),
        "sham_ctrl_n": int(len(sham_ctrl)),
        "zero_ctrl_n": int(len(zero_ctrl)),
        "pos_ctrl_n": int(len(pos_ctrl)),
        "pos_caught": pos_caught,
        "false_alarms": false_alarms,
        "unexpected_sdc": unexpected_sdc,
        "sdc_cp975_pct": clopper_pearson_zero_upper(len(active), 0.025) * 100.0,
        "fp_cp975_pct": clopper_pearson_zero_upper(len(zero_ctrl), 0.025) * 100.0,
        "rng_mode": str(trials["rng_mode"].iloc[0]),
        "rng_identifier": str(trials["rng_identifier"].iloc[0]),
        "campaign_id": str(trials["campaign_id"].iloc[0]),
    }


def verify_artifact_integrity() -> Dict[str, Any]:
    """Live SHA-256 verification against baseline_integrity_hashes.json and handover manifest."""
    base_path = REPO_ROOT / "research_phase3_randomized" / "baseline_integrity_hashes.json"
    manifest_path = REPO_ROOT / "docs" / "handover" / "reproducibility_manifest.json"

    base_total, base_match = 0, 0
    base_mismatches: List[str] = []
    if base_path.exists():
        base_map = json.loads(base_path.read_text(encoding="utf-8"))
        base_total = len(base_map)
        for rel, expected_hash in base_map.items():
            fp = REPO_ROOT / rel
            if fp.exists() and hashlib.sha256(fp.read_bytes()).hexdigest() == expected_hash:
                base_match += 1
            else:
                base_mismatches.append(rel)

    man_total, man_match = 0, 0
    man_mismatches: List[str] = []
    if manifest_path.exists():
        man = json.loads(manifest_path.read_text(encoding="utf-8"))
        artifacts = man.get("artifacts", []) if isinstance(man, dict) else []
        man_total = len(artifacts)
        for entry in artifacts:
            rel = entry.get("relative_path") or entry.get("path", "")
            fp = REPO_ROOT / rel
            if rel and fp.is_file() and hashlib.sha256(fp.read_bytes()).hexdigest() == entry.get("sha256"):
                man_match += 1
            else:
                man_mismatches.append(rel)

    return {
        "baseline_total": base_total,
        "baseline_match": base_match,
        "baseline_mismatches": base_mismatches,
        "manifest_total": man_total,
        "manifest_match": man_match,
        "manifest_mismatches": man_mismatches,
    }


def load_all_datasets() -> Dict[str, Any]:
    return {
        "phase1": load_phase1_data(),
        "phase2": load_phase2_data(),
        "phase3": load_phase3_data(),
        "integrity": verify_artifact_integrity(),
    }
