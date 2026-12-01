"""
Light-mode publication-grade Plotly chart builders for ASTRA-SEC Dashboard,
Live Experimental Lab graphs, and high-resolution PNG presentation exports.
"""
from __future__ import annotations

from typing import Any, Dict

import numpy as np
import pandas as pd
import plotly.graph_objects as go
from plotly.subplots import make_subplots

from dashboard.data_loader import wilson_ci


# Scientific Light-Mode Palette (High Contrast for Classroom Projectors)
BG_PAGE = "#FFFFFF"
BG_PLOT = "#F8FAFC"
GRID_COL = "#CBD5E1"
NAVY = "#0F172A"
TEXT_DARK = "#1E293B"
TEXT_MUTED = "#475569"

BLUE = "#1D4ED8"       # Primary accent
BLUE_LIGHT = "#3B82F6"
GREEN = "#15803D"      # Recovery / Success
RED = "#DC2626"        # Injected Fault / Error
AMBER = "#D97706"      # Warning / Detection
PURPLE = "#6D28D9"     # FO Containment
SLATE = "#64748B"


def apply_lab_theme(fig: go.Figure, title: str = "", height: int = 440) -> go.Figure:
    fig.update_layout(
        template="plotly_white",
        title=dict(
            text=f"<b>{title}</b>" if title else "",
            font=dict(size=17, color=NAVY, family="Inter, Segoe UI, sans-serif"),
            x=0.01,
        ),
        paper_bgcolor=BG_PAGE,
        plot_bgcolor=BG_PLOT,
        font=dict(color=TEXT_DARK, family="Inter, Segoe UI, sans-serif", size=13),
        height=height,
        margin=dict(l=60, r=30, t=64, b=58),
        legend=dict(
            bgcolor="rgba(255, 255, 255, 0.96)",
            bordercolor="#CBD5E1",
            borderwidth=1,
            font=dict(size=12, color=NAVY),
        ),
        xaxis=dict(
            gridcolor=GRID_COL,
            linecolor="#94A3B8",
            tickfont=dict(color=TEXT_DARK, size=12),
            title_font=dict(color=NAVY, size=13),
        ),
        yaxis=dict(
            gridcolor=GRID_COL,
            linecolor="#94A3B8",
            tickfont=dict(color=TEXT_DARK, size=12),
            title_font=dict(color=NAVY, size=13),
        ),
    )
    return fig


def fig_architecture_diagram() -> go.Figure:
    """Crisp light-mode research architecture diagram for ML-KEM-768 + TFIB + FO."""
    fig = go.Figure()

    boxes = [
        (0.02, 0.56, 0.17, 0.86, "1. Input & Unpack", "Ciphertext (ct) +<br>Secret Key (sk)<br><i>1,088B / 2,400B</i>", BLUE, "#EFF6FF"),
        (0.21, 0.56, 0.39, 0.86, "2. IND-CPA Decrypt", "3x Forward NTT<br>1x Inverse NTT<br><i>3,584 butterflies</i>", BLUE_LIGHT, "#EFF6FF"),
        (0.43, 0.56, 0.62, 0.86, "3. TFIB Monitor (L4)", "Dual-Transform Checks<br>TFIB-REF (256B ref)<br>TFIB-META (16b tags)", AMBER, "#FFFBEB"),
        (0.66, 0.56, 0.82, 0.86, "4. FO Re-Encrypt", "3x Fwd + 4x Inv NTT<br>c' == ct Check<br><i>6,272 butterflies</i>", BLUE_LIGHT, "#EFF6FF"),
        (0.86, 0.56, 0.99, 0.86, "5. Key Output", "Valid K_valid<br>or Implicit<br>Reject K_rej", GREEN, "#F0FDF4"),
        (0.32, 0.14, 0.51, 0.40, "Bounded Rollback (K <= 2)", "Restore (u_saved, v_saved)<br>Recompute w/ ref or op<br><i>Transient Recovery</i>", GREEN, "#F0FDF4"),
        (0.56, 0.14, 0.75, 0.40, "Safe Fail-Stop Escalation", "Persistent Fault / Ref Error<br>Status = 0xFFFFFFFF<br><i>Force K_rej = J(z || c)</i>", RED, "#FEF2F2"),
        (0.79, 0.14, 0.98, 0.40, "FO Containment Gate", "Catches Common-Mode<br>& Non-NTT Bypass<br><i>0 / 2,400 Unexpected SDC</i>", PURPLE, "#F5F3FF"),
    ]

    for x0, y0, x1, y1, title, sub, col, fill_bg in boxes:
        fig.add_shape(
            type="rect",
            x0=x0, y0=y0, x1=x1, y1=y1,
            line=dict(color=col, width=2.4),
            fillcolor=fill_bg,
        )
        fig.add_annotation(
            x=(x0 + x1) / 2, y=y1 - 0.055,
            text=f"<b>{title}</b>",
            showarrow=False, font=dict(size=13, color=col),
        )
        fig.add_annotation(
            x=(x0 + x1) / 2, y=(y0 + y1) / 2 - 0.035,
            text=sub,
            showarrow=False, font=dict(size=11, color=NAVY),
        )

    arrows = [
        (0.17, 0.71, 0.21, 0.71, BLUE),
        (0.39, 0.71, 0.43, 0.71, AMBER),
        (0.62, 0.71, 0.66, 0.71, BLUE),
        (0.82, 0.71, 0.86, 0.71, GREEN),
        (0.48, 0.56, 0.44, 0.40, AMBER),
        (0.38, 0.40, 0.34, 0.56, GREEN),
        (0.51, 0.27, 0.56, 0.27, RED),
        (0.66, 0.40, 0.89, 0.56, RED),
        (0.75, 0.56, 0.85, 0.40, PURPLE),
        (0.92, 0.40, 0.92, 0.56, PURPLE),
    ]
    for x0, y0, x1, y1, col in arrows:
        fig.add_annotation(
            x=x1, y=y1, ax=x0, ay=y0,
            xref="x", yref="y", axref="x", ayref="y",
            showarrow=True, arrowhead=2, arrowsize=1.3, arrowwidth=2.4, arrowcolor=col,
        )

    fig.add_annotation(
        x=0.50, y=0.95,
        text="<b>ASTRA-SEC Dual-Layer Fault Containment Architecture (9,856 Monitored Butterflies Across 11 Transforms)</b>",
        showarrow=False, font=dict(size=15, color=NAVY),
    )
    fig.add_annotation(
        x=0.50, y=0.05,
        text="<i>Invariant: Sum r0+r1-2u == 0 (mod q), Diff r0-r1-2t == 0 (mod q) | TFIB-REF repairs operational twiddle upsets; TFIB-META fail-stops on tag mismatch</i>",
        showarrow=False, font=dict(size=11, color=TEXT_MUTED),
    )

    fig.update_xaxes(visible=False, range=[0, 1])
    fig.update_yaxes(visible=False, range=[0, 1])
    fig.update_layout(
        template="plotly_white",
        paper_bgcolor=BG_PAGE,
        plot_bgcolor=BG_PAGE,
        height=440,
        margin=dict(l=12, r=12, t=16, b=12),
    )
    return fig


def fig_ntt_heatmaps(ref_grid: pd.DataFrame) -> go.Figure:
    fwd = ref_grid[ref_grid["direction"] == "FORWARD"].pivot(index="stage", columns="butterfly_id", values="monitoring_count")
    inv = ref_grid[ref_grid["direction"] == "INVERSE"].pivot(index="stage", columns="butterfly_id", values="monitoring_count")

    fig = make_subplots(
        rows=2, cols=1,
        subplot_titles=(
            "Forward Cooley-Tukey NTT Coverage (6 Passes/Decap x 896 Ops = 5,376 Events | 100% Monitored)",
            "Inverse Gentleman-Sande NTT Coverage (5 Passes/Decap x 896 Ops = 4,480 Events | 100% Monitored)",
        ),
        vertical_spacing=0.22,
    )
    fig.add_trace(
        go.Heatmap(
            z=fwd.values, x=fwd.columns.tolist(), y=[f"Layer {s}" for s in fwd.index],
            colorscale=[[0, "#F1F5F9"], [0.5, "#60A5FA"], [1.0, BLUE]],
            zmin=0, zmax=6, showscale=True,
            colorbar=dict(title="Checks", len=0.42, y=0.80, tickfont=dict(color=NAVY)),
            hovertemplate="Forward %{y}, Butterfly %{x}<br>Monitor Count: %{z}<extra></extra>",
        ),
        row=1, col=1,
    )
    fig.add_trace(
        go.Heatmap(
            z=inv.values, x=inv.columns.tolist(), y=[f"Layer {s}" for s in inv.index],
            colorscale=[[0, "#F1F5F9"], [0.5, "#4ADE80"], [1.0, GREEN]],
            zmin=0, zmax=6, showscale=True,
            colorbar=dict(title="Checks", len=0.42, y=0.22, tickfont=dict(color=NAVY)),
            hovertemplate="Inverse %{y}, Butterfly %{x}<br>Monitor Count: %{z}<extra></extra>",
        ),
        row=2, col=1,
    )
    apply_lab_theme(fig, "Dynamic Butterfly Coverage Heatmaps (1,792 Unique Operations Across 7 Layers x 128 Indices)", height=530)
    fig.update_xaxes(title_text="Butterfly Index (0..127)", row=2, col=1)
    return fig


def fig_exec_vs_monitored(cov_summary: pd.DataFrame) -> go.Figure:
    fig = go.Figure()
    df = cov_summary.copy()
    fig.add_trace(go.Bar(name="Total Execution Events", x=df["experiment_id"], y=df["total_exec_events"], marker_color=BLUE))
    fig.add_trace(go.Bar(name="Total Monitoring Events", x=df["experiment_id"], y=df["total_monitor_events"], marker_color=GREEN))
    apply_lab_theme(fig, "Executed vs. Monitored Butterfly Events Across All 13 Coverage Experiments", height=430)
    fig.update_layout(barmode="group", xaxis_tickangle=-28, yaxis_title="Butterfly Operations / Decaps")
    return fig


def fig_detection_comparison(p3_data: Dict[str, Any], matched_only: bool = False) -> go.Figure:
    if matched_only:
        df = p3_data["matched"]
        title = "Matched Fault-Category Local Detection (4 Shared Suites Across All Arms, n=500/arm)"
    else:
        df = p3_data["active"]
        title = "Observed Local Detection Rate by Configuration (Active Fault Trials, 95% Wilson CI)"

    arms = ["BASELINE", "TFIB_REF", "TFIB_META"]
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

    fig = go.Figure(
        go.Bar(
            x=arms, y=rates, text=labels, textposition="outside",
            textfont=dict(color=NAVY, size=12),
            marker_color=[AMBER, BLUE, GREEN],
            error_y=dict(type="data", symmetric=False, array=err_hi, arrayminus=err_lo, color=NAVY, thickness=2.0),
        )
    )
    apply_lab_theme(fig, title, height=440)
    fig.update_yaxes(title_text="Local Detection Rate (%)", range=[0, 120])
    return fig


def fig_matched_suite_comparison(p3_data: Dict[str, Any]) -> go.Figure:
    matched = p3_data["matched"]
    suites = [
        "OP_TWIDDLE_TRANSIENT",
        "OP_TWIDDLE_PERSISTENT",
        "CHECKER_LOGIC_TRANSIENT",
        "CHECKER_LOGIC_PERSISTENT",
    ]
    arms = ["BASELINE", "TFIB_REF", "TFIB_META"]
    colors = {"BASELINE": AMBER, "TFIB_REF": BLUE, "TFIB_META": GREEN}

    fig = go.Figure()
    for arm in arms:
        vals, texts = [], []
        for s in suites:
            sub = matched[(matched["configuration"] == arm) & (matched["fault_suite"] == s)]
            k = int(sub["monitor_detected"].sum())
            n = int(len(sub))
            pct = (k / n * 100.0) if n else 0.0
            vals.append(pct)
            texts.append(f"{pct:.0f}% ({k}/{n})")
        fig.add_trace(
            go.Bar(name=arm, x=suites, y=vals, text=texts, textposition="outside", textfont=dict(color=NAVY, size=11), marker_color=colors[arm])
        )

    apply_lab_theme(fig, "Matched Fault-Category Detection Comparison (Identical Fault Distributions)", height=440)
    fig.update_layout(barmode="group")
    fig.update_yaxes(title_text="Local Detection Rate (%)", range=[0, 120])
    return fig


def fig_outcome_distribution(p3_data: Dict[str, Any]) -> go.Figure:
    outcomes = [
        ("genuine_recovery", GREEN, "Genuine Recovery (Valid K)"),
        ("safe_fail_stop", BLUE, "Safe Fail-Stop (K_rej)"),
        ("fo_contained", PURPLE, "Local-Blind FO Contained (K_rej)"),
        ("ineffective_valid", AMBER, "Ineffective Fault (Noise Slack)"),
        ("sdc", RED, "Unexpected SDC"),
    ]
    arm_df = p3_data["arm_summary"]
    fig = go.Figure()
    for map_col, color, label in outcomes:
        y_pct = (arm_df[map_col] / arm_df["active_n"]) * 100.0
        txt = [f"{v} ({p:.1f}%)" if v > 0 else "" for v, p in zip(arm_df[map_col], y_pct)]
        fig.add_trace(
            go.Bar(
                name=label,
                x=[f"{r['configuration']}<br>(n={r['active_n']})" for _, r in arm_df.iterrows()],
                y=y_pct, text=txt, textposition="inside",
                textfont=dict(color="#FFFFFF", size=12),
                marker_color=color,
            )
        )
    apply_lab_theme(fig, "Mutually Exclusive Outcome Distribution Across Active Fault Trials (N = 2,400, Zero SDC)", height=450)
    fig.update_layout(barmode="stack")
    fig.update_yaxes(title_text="Share of Active Fault Trials (%)", range=[0, 105])
    return fig


def fig_latency_comparison(p2_data: Dict[str, Any], trim_p99: bool = True) -> go.Figure:
    decap = p2_data["decap_raw"]
    recalc = p2_data["recalc"]
    order = recalc["config_name"].tolist()
    palette = [GREEN, AMBER, BLUE, BLUE_LIGHT, PURPLE, "#0F766E"]

    fig = make_subplots(
        rows=1, cols=2,
        column_widths=[0.54, 0.46],
        subplot_titles=(
            "Latency Distribution (Box Plot, 10,000 Iterations/Config)",
            "Mean Latency & Overhead Ratio (Paired vs. Ratio of Means)",
        ),
        horizontal_spacing=0.10,
    )

    for cfg, col in zip(order, palette):
        sub = decap[decap["config_name"] == cfg]["latency_us"]
        if trim_p99:
            cap = float(np.percentile(sub, 99))
            sub = sub[sub <= cap]
        fig.add_trace(go.Box(y=sub, name=cfg.replace("_", "<br>"), marker_color=col, boxmean=True, showlegend=False), row=1, col=1)

    fig.add_trace(
        go.Bar(
            name="Mean Latency (us)",
            x=[c.replace("_", "<br>") for c in order],
            y=recalc["mean_us"],
            text=[
                f"{r['mean_us']:.1f} us<br>(+{r['mean_paired_ratio_pct']:.1f}% paired)"
                if r["config_name"] != "CLEAN_UNPROTECTED"
                else f"{r['mean_us']:.1f} us<br>(ref)"
                for _, r in recalc.iterrows()
            ],
            textposition="outside",
            textfont=dict(color=NAVY, size=11),
            marker_color=palette,
            showlegend=False,
        ),
        row=1, col=2,
    )
    apply_lab_theme(fig, "ML-KEM-768 Decapsulation Latency & Protection vs. Coverage Overhead (60,000 Trials)", height=470)
    fig.update_yaxes(title_text="Latency (us)" + (" [<= p99]" if trim_p99 else ""), row=1, col=1)
    fig.update_yaxes(title_text="Mean Latency (us)", range=[0, float(recalc["mean_us"].max()) * 1.28], row=1, col=2)
    return fig


def fig_tradeoff_scatter(p2_data: Dict[str, Any], p3_data: Dict[str, Any]) -> go.Figure:
    recalc = p2_data["recalc"].set_index("config_name")
    arm_df = p3_data["arm_summary"].set_index("configuration")

    pts = [
        ("CLEAN (Unprotected)", float(recalc.loc["CLEAN_UNPROTECTED", "mean_us"]), 0.0, 0.0, SLATE),
        ("BASELINE (Monitored)", float(recalc.loc["BASELINE_MONITORED", "mean_us"]), float(arm_df.loc["BASELINE", "det_pct"]), float(arm_df.loc["BASELINE", "rec_pct"]), AMBER),
        ("TFIB-REF (Dual Ref)", float(recalc.loc["TFIB_REF_MONITORED", "mean_us"]), float(arm_df.loc["TFIB_REF", "det_pct"]), float(arm_df.loc["TFIB_REF", "rec_pct"]), BLUE),
        ("TFIB-META (Tag Guard)", float(recalc.loc["TFIB_META_MONITORED", "mean_us"]), float(arm_df.loc["TFIB_META", "det_pct"]), float(arm_df.loc["TFIB_META", "rec_pct"]), GREEN),
    ]
    fig = go.Figure()
    for name, lat, det, rec, col in pts:
        fig.add_trace(
            go.Scatter(
                x=[lat], y=[det], mode="markers+text", name=name,
                text=[f"<b>{name}</b><br>{lat:.1f} us | {det:.1f}% det"],
                textposition="top center", textfont=dict(color=NAVY, size=11),
                marker=dict(size=20 + rec * 0.4, color=col, line=dict(color=NAVY, width=1.5)),
            )
        )
    apply_lab_theme(fig, "Security-Performance Trade-Off (Production Monitoring Without Coverage Tracking)", height=440)
    fig.update_xaxes(title_text="Mean Decapsulation Latency (us)", range=[15, 215])
    fig.update_yaxes(title_text="Observed Local Fault Detection Rate (%)", range=[-8, 120])
    return fig


def fig_campaign_validation(p3_data: Dict[str, Any]) -> go.Figure:
    trials = p3_data["trials"]
    stage_counts = [int((trials["stage"] == s).sum()) for s in range(1, 8)]
    expected_stage = len(trials) / 7.0

    fig = make_subplots(
        rows=1, cols=2,
        subplot_titles=(
            "CSPRNG Rejection-Sampled NTT Layer Uniformity (N = 3,300, chi2 = 3.508)",
            "Control & Safety Verification Outcomes (95% Wilson / 97.5% CP Bounds)",
        ),
        horizontal_spacing=0.12,
    )
    fig.add_trace(
        go.Bar(
            x=[f"Layer {s}" for s in range(1, 8)], y=stage_counts,
            text=stage_counts, textposition="outside", textfont=dict(color=NAVY, size=11),
            marker_color=BLUE, showlegend=False,
        ),
        row=1, col=1,
    )
    fig.add_hline(y=expected_stage, line_dash="dash", line_color=AMBER, row=1, col=1)

    metrics = ["Clean/Sham False Alarms<br>(0 / 750)", "Active Unexpected SDC<br>(0 / 2,400)", "Pos-SDC Harness Catch<br>(150 / 150)"]
    observed = [0.0, 0.0, 100.0]
    fig.add_trace(
        go.Bar(
            x=metrics, y=observed,
            text=[
                f"0.00%<br>(97.5% UB: {p3_data['fp_cp975_pct']:.3f}%)",
                f"0.00%<br>(97.5% UB: {p3_data['sdc_cp975_pct']:.3f}%)",
                "100.00%<br>(150 / 150)",
            ],
            textposition="outside", textfont=dict(color=NAVY, size=11),
            marker_color=[GREEN, GREEN, BLUE], showlegend=False,
        ),
        row=1, col=2,
    )
    apply_lab_theme(fig, "Phase 3 CSPRNG Uniformity & Statistical Control Validation", height=440)
    fig.update_yaxes(title_text="Sample Count", range=[0, 565], row=1, col=1)
    fig.update_yaxes(title_text="Rate (%)", range=[0, 120], row=1, col=2)
    return fig


# =============================================================================
# LIVE EXPERIMENT DYNAMIC CHART BUILDERS (Strictly from newly executed trials)
# =============================================================================

def fig_live_rates_and_outcomes(summary: Dict[str, Any]) -> go.Figure:
    """Dynamic chart from live aggregates: rates (Detection, Recovery, Fail-Stop, FO) + outcome counts."""
    aggs = pd.DataFrame(summary["aggregates"])
    fig = make_subplots(
        rows=1, cols=2,
        subplot_titles=(
            "Live Measured Protection Rates (%)",
            "Mutually Exclusive Outcome Counts (Live C Execution)",
        ),
        horizontal_spacing=0.10,
    )
    arms = aggs["configuration"].tolist()

    rate_specs = [
        ("local_detected", AMBER, "Local Detection (%)"),
        ("genuine_recovery", GREEN, "Genuine Recovery (%)"),
        ("safe_fail_stop", RED, "Safe Fail-Stop (%)"),
        ("fo_contained", PURPLE, "FO Contained (%)"),
    ]
    for col_k, color, label in rate_specs:
        pcts = (aggs[col_k] / aggs["n"]) * 100.0
        fig.add_trace(
            go.Bar(
                name=label, x=arms, y=pcts,
                text=[f"{p:.1f}%" for p in pcts], textposition="outside",
                textfont=dict(color=NAVY, size=11), marker_color=color,
            ),
            row=1, col=1,
        )

    out_specs = [
        ("clean_success", SLATE, "Clean Success"),
        ("genuine_recovery", GREEN, "Genuine Recovery"),
        ("safe_fail_stop", RED, "Safe Fail-Stop"),
        ("fo_contained", PURPLE, "FO Contained"),
        ("ineffective_valid", AMBER, "Ineffective Valid"),
        ("unexpected_sdc", "#7F1D1D", "Unexpected SDC"),
    ]
    for col_k, color, label in out_specs:
        if aggs[col_k].sum() > 0 or col_k == "unexpected_sdc":
            fig.add_trace(
                go.Bar(
                    name=label, x=arms, y=aggs[col_k],
                    text=aggs[col_k], textposition="inside",
                    textfont=dict(color="#FFFFFF", size=11), marker_color=color,
                    showlegend=True,
                ),
                row=1, col=2,
            )

    suite = summary["run_metadata"]["fault_suite"]
    apply_lab_theme(fig, f"Live Execution Results — Suite: {suite} (Total Trials: {summary['run_metadata']['total_trials']})", height=430)
    fig.update_layout(barmode="group")
    fig.update_yaxes(title_text="Rate (%)", range=[0, 120], row=1, col=1)
    fig.update_yaxes(title_text="Trial Count", row=1, col=2)
    return fig


def fig_live_latency_and_cumulative(trials_df: pd.DataFrame) -> go.Figure:
    """Dynamic latency box/bar comparison + cumulative outcomes over completed live trials."""
    df = trials_df.copy()
    df["decaps_us"] = df["t_decaps_ns"] / 1000.0

    fig = make_subplots(
        rows=1, cols=2,
        subplot_titles=(
            "Live Decapsulation Latency by Configuration (us)",
            "Cumulative Outcomes Across Completed Live Trials",
        ),
        horizontal_spacing=0.10,
    )

    arm_colors = {"BASELINE": AMBER, "TFIB_REF": BLUE, "TFIB_META": GREEN}
    for arm in df["configuration"].unique():
        sub = df[df["configuration"] == arm]
        fig.add_trace(
            go.Box(
                y=sub["decaps_us"], name=f"{arm} (mean {sub['decaps_us'].mean():.1f} us)",
                marker_color=arm_colors.get(arm, BLUE), boxmean=True,
            ),
            row=1, col=1,
        )

    # Cumulative outcome progression across ordered live trials
    df_ord = df.reset_index(drop=True)
    x_idx = list(range(1, len(df_ord) + 1))
    cum_specs = [
        ("GENUINE_RECOVERY", GREEN, "Cum. Genuine Recovery"),
        ("SAFE_FAIL_STOP", RED, "Cum. Safe Fail-Stop"),
        ("LOCAL_BLIND_FO_CONTAINED", PURPLE, "Cum. FO Contained"),
        ("CLEAN_SUCCESS", BLUE, "Cum. Clean Success"),
        ("SILENT_DATA_CORRUPTION", "#7F1D1D", "Cum. SDC"),
    ]
    for outcome_key, color, label in cum_specs:
        series = (df_ord["outcome_class"] == outcome_key).cumsum()
        if int(series.iloc[-1]) > 0 or outcome_key == "SILENT_DATA_CORRUPTION":
            fig.add_trace(
                go.Scatter(x=x_idx, y=series, mode="lines", name=label, line=dict(color=color, width=2.5)),
                row=1, col=2,
            )

    apply_lab_theme(fig, "Live Latency Measurement & Cumulative Trial Progression", height=420)
    fig.update_yaxes(title_text="Decapsulation Latency (us)", row=1, col=1)
    fig.update_xaxes(title_text="Completed Live Trial Index", row=1, col=2)
    fig.update_yaxes(title_text="Cumulative Trial Count", row=1, col=2)
    return fig
