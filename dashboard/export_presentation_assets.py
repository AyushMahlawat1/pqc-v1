"""
Exports 6 high-resolution presentation-ready PNG charts into dashboard/presentation_assets/
using verified datasets loaded dynamically via dashboard.data_loader.
"""
from __future__ import annotations

import sys
from pathlib import Path

from plotly.subplots import make_subplots
import plotly.graph_objects as go

REPO_ROOT = Path(__file__).resolve().parent.parent
if str(REPO_ROOT) not in sys.path:
    sys.path.insert(0, str(REPO_ROOT))

from dashboard.charts import (  # noqa: E402
    AMBER,
    BLUE,
    GREEN,
    NAVY,
    apply_lab_theme,
    fig_architecture_diagram,
    fig_campaign_validation,
    fig_detection_comparison,
    fig_latency_comparison,
    fig_matched_suite_comparison,
    fig_ntt_heatmaps,
    fig_outcome_distribution,
)
from dashboard.data_loader import load_all_datasets, wilson_ci  # noqa: E402


OUT_DIR = REPO_ROOT / "dashboard" / "presentation_assets"


def build_combined_detection_slide(p3_data) -> go.Figure:
    """Side-by-side slide showing matched fault categories + aggregate with 95% Wilson CIs."""
    fig = make_subplots(
        rows=1, cols=2,
        subplot_titles=(
            "Matched Categories (4 Shared Suites, n=500/arm)",
            "All Active Faults (Asymmetric Quotas, N=2,400)",
        ),
        horizontal_spacing=0.10,
    )
    arms = ["BASELINE", "TFIB_REF", "TFIB_META"]
    colors = [AMBER, BLUE, GREEN]

    for col_idx, df in [(1, p3_data["matched"]), (2, p3_data["active"])]:
        rates, err_lo, err_hi, labels = [], [], [], []
        for arm in arms:
            sub = df[df["configuration"] == arm]
            n = int(len(sub))
            k = int(sub["monitor_detected"].sum())
            p, lo, hi = wilson_ci(k, n)
            rates.append(p * 100.0)
            err_lo.append((p - lo) * 100.0)
            err_hi.append((hi - p) * 100.0)
            labels.append(f"{p*100:.2f}%<br>({k}/{n})")
        fig.add_trace(
            go.Bar(
                x=arms, y=rates, text=labels, textposition="outside",
                textfont=dict(color=NAVY, size=12),
                marker_color=colors, showlegend=False,
                error_y=dict(type="data", symmetric=False, array=err_hi, arrayminus=err_lo, color="#0F172A", thickness=2.0),
            ),
            row=1, col=col_idx,
        )
    apply_lab_theme(fig, "ML-KEM-768 Local Fault Detection Comparison (95% Wilson CIs)", height=620)
    fig.update_yaxes(title_text="Local Detection Rate (%)", range=[0, 118], row=1, col=1)
    fig.update_yaxes(range=[0, 118], row=1, col=2)
    return fig


def main():
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    data = load_all_datasets()
    p1, p2, p3 = data["phase1"], data["phase2"], data["phase3"]

    exports = [
        ("01_fault_detection_comparison.png", build_combined_detection_slide(p3), 1500, 760),
        ("02_fault_outcome_distribution.png", fig_outcome_distribution(p3), 1450, 760),
        ("03_ntt_coverage_heatmap.png", fig_ntt_heatmaps(p1["ref_grid"]), 1550, 860),
        ("04_decap_latency_comparison.png", fig_latency_comparison(p2, trim_p99=True), 1600, 820),
        ("05_randomized_campaign_validation.png", fig_campaign_validation(p3), 1550, 760),
        ("06_research_architecture_diagram.png", fig_architecture_diagram(), 1550, 760),
    ]

    for filename, fig, w, h in exports:
        out_path = OUT_DIR / filename
        fig.update_layout(width=w, height=h)
        fig.write_image(str(out_path), width=w, height=h, scale=2)
        print(f"Exported {out_path} ({out_path.stat().st_size:,} bytes)")


if __name__ == "__main__":
    main()
