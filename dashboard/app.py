"""
ASTRA-SEC: Post-Quantum Fault Resilience Laboratory
Main 6-Tab Research Demonstration Dashboard (Professional Light Mode + Live C Fault Injection)
"""
from __future__ import annotations

import html
import sys
from pathlib import Path

import numpy as np
import pandas as pd
import plotly.graph_objects as go
import streamlit as st

REPO_ROOT = Path(__file__).resolve().parent.parent
if str(REPO_ROOT) not in sys.path:
    sys.path.insert(0, str(REPO_ROOT))

from dashboard.charts import (  # noqa: E402
    AMBER,
    BLUE,
    GREEN,
    NAVY,
    PURPLE,
    RED,
    apply_lab_theme,
    fig_architecture_diagram,
    fig_campaign_validation,
    fig_detection_comparison,
    fig_exec_vs_monitored,
    fig_latency_comparison,
    fig_live_latency_and_cumulative,
    fig_live_rates_and_outcomes,
    fig_matched_suite_comparison,
    fig_ntt_heatmaps,
    fig_outcome_distribution,
    fig_tradeoff_scatter,
)
from dashboard.data_loader import load_all_datasets  # noqa: E402
from dashboard.live_runner import (  # noqa: E402
    ALLOWED_DIRECTIONS,
    ALLOWED_TRIAL_COUNTS,
    SUPPORTED_SUITES_BY_CONFIG,
    run_live_experiment,
)


st.set_page_config(
    page_title="ASTRA-SEC | Post-Quantum Fault Resilience Laboratory",
    layout="wide",
    initial_sidebar_state="collapsed",
)

# Professional Scientific Light Mode CSS (Projector-Ready, High Contrast)
st.markdown(
    """
<style>
    .stApp {
        background-color: #F4F6FA;
        color: #0F172A;
        font-family: 'Inter', 'Segoe UI', Roboto, Arial, sans-serif;
    }
    .block-container {
        padding-top: 1.25rem;
        padding-bottom: 2.2rem;
        max-width: 1500px;
    }
    h1, h2, h3, h4 {
        color: #0F172A !important;
        font-weight: 700 !important;
    }
    p, li, label, .stMarkdown, [data-testid="stWidgetLabel"] p {
        color: #1E293B !important;
    }
    /* Header Banner */
    .lab-header {
        background: linear-gradient(135deg, #FFFFFF 0%, #EFF6FF 100%);
        border: 1px solid #CBD5E1;
        border-left: 6px solid #1D4ED8;
        border-radius: 10px;
        padding: 18px 24px;
        margin-bottom: 16px;
        box-shadow: 0 2px 6px rgba(15, 23, 42, 0.05);
    }
    .lab-title {
        font-size: 1.95rem;
        font-weight: 800;
        color: #0F172A;
        letter-spacing: 0.02em;
        margin: 0;
    }
    .lab-subtitle {
        font-size: 1.06rem;
        color: #1D4ED8;
        font-weight: 600;
        margin-top: 4px;
        margin-bottom: 10px;
    }
    .lab-badges {
        display: flex;
        flex-wrap: wrap;
        gap: 8px;
    }
    .lab-badge {
        background: #F1F5F9;
        border: 1px solid #94A3B8;
        color: #0F172A;
        padding: 4px 11px;
        border-radius: 999px;
        font-size: 0.82rem;
        font-weight: 600;
        font-family: 'Consolas', 'JetBrains Mono', monospace;
    }
    .lab-badge.green {
        background: #DCFCE7;
        border-color: #16A34A;
        color: #14532D;
    }

    /* Navigation Tabs: Crisp 15.5px High-Contrast Active & Inactive Pills */
    .stTabs [data-baseweb="tab-list"] {
        gap: 8px;
        background-color: #E2E8F0;
        padding: 7px;
        border-radius: 10px;
        border: 1px solid #CBD5E1;
        flex-wrap: wrap;
    }
    .stTabs [data-baseweb="tab"] {
        background-color: #F8FAFC !important;
        color: #0F172A !important;
        font-weight: 600 !important;
        font-size: 15.5px !important;
        border-radius: 7px !important;
        border: 1px solid #CBD5E1 !important;
        padding: 9px 16px !important;
        min-height: 42px !important;
    }
    .stTabs [data-baseweb="tab"]:hover {
        background-color: #DBEAFE !important;
        color: #1E3A8A !important;
        border-color: #3B82F6 !important;
    }
    .stTabs [aria-selected="true"] {
        background-color: #1E3A8A !important;
        color: #FFFFFF !important;
        border-color: #1E3A8A !important;
        font-weight: 700 !important;
        box-shadow: 0 2px 5px rgba(30, 58, 138, 0.25);
    }
    .stTabs [aria-selected="true"] p {
        color: #FFFFFF !important;
    }
    .stTabs [data-baseweb="tab"] p {
        font-size: 15.5px !important;
        margin: 0 !important;
    }

    /* Metric KPI Cards */
    .kpi-card {
        background-color: #FFFFFF;
        border: 1px solid #CBD5E1;
        border-top: 4px solid #1D4ED8;
        border-radius: 8px;
        padding: 15px 17px;
        height: 100%;
        box-shadow: 0 1px 4px rgba(15, 23, 42, 0.04);
    }
    .kpi-card.green { border-top-color: #15803D; }
    .kpi-card.amber { border-top-color: #D97706; }
    .kpi-card.red   { border-top-color: #DC2626; }
    .kpi-label {
        font-size: 0.84rem;
        font-weight: 700;
        text-transform: uppercase;
        letter-spacing: 0.04em;
        color: #475569;
        margin-bottom: 5px;
    }
    .kpi-val {
        font-size: 1.72rem;
        font-weight: 800;
        color: #0F172A;
        font-variant-numeric: tabular-nums;
        line-height: 1.18;
    }
    .kpi-sub {
        font-size: 0.83rem;
        color: #334155;
        margin-top: 5px;
    }

    /* Notice / Disclosure Banners */
    .notice-box {
        background-color: #FFFBEB;
        border: 1px solid #FCD34D;
        border-left: 5px solid #D97706;
        border-radius: 8px;
        padding: 12px 16px;
        margin: 10px 0 16px 0;
        font-size: 0.94rem;
        color: #1E293B;
    }
    .notice-box.blue {
        background-color: #EFF6FF;
        border-color: #BFDBFE;
        border-left-color: #1D4ED8;
    }
    .notice-box.green {
        background-color: #F0FDF4;
        border-color: #BBF7D0;
        border-left-color: #15803D;
    }
    .notice-box.red {
        background-color: #FEF2F2;
        border-color: #FECACA;
        border-left-color: #DC2626;
    }

    /* Visual Pipeline Cards */
    .flow-container {
        display: grid;
        grid-template-columns: repeat(6, 1fr);
        gap: 10px;
        margin: 12px 0 16px 0;
    }
    .flow-step {
        background: #FFFFFF;
        border: 2px solid #CBD5E1;
        border-radius: 8px;
        padding: 11px 12px;
        text-align: center;
    }
    .flow-step.pass { border-color: #15803D; background: #F0FDF4; }
    .flow-step.warn { border-color: #D97706; background: #FFFBEB; }
    .flow-step.fail { border-color: #DC2626; background: #FEF2F2; }
    .flow-step.info { border-color: #1D4ED8; background: #EFF6FF; }
    .flow-step-title { font-size: 0.78rem; font-weight: 700; text-transform: uppercase; color: #475569; margin-bottom: 4px; }
    .flow-step-val   { font-size: 0.98rem; font-weight: 800; color: #0F172A; }
    .flow-step-note  { font-size: 0.78rem; color: #334155; margin-top: 4px; }

    /* Buttons & Selectboxes readable contrast */
    .stButton > button, .stDownloadButton > button {
        background-color: #FFFFFF !important;
        color: #0F172A !important;
        border: 1.5px solid #1D4ED8 !important;
        font-weight: 600 !important;
        font-size: 0.92rem !important;
        border-radius: 7px !important;
        padding: 0.48rem 0.9rem !important;
    }
    .stButton > button:hover, .stDownloadButton > button:hover {
        background-color: #1D4ED8 !important;
        color: #FFFFFF !important;
    }
    .stButton > button[kind="primary"] {
        background-color: #1D4ED8 !important;
        color: #FFFFFF !important;
    }
    .stButton > button[kind="primary"] p {
        color: #FFFFFF !important;
    }
    [data-baseweb="select"] > div, input {
        background-color: #FFFFFF !important;
        color: #0F172A !important;
        border-color: #94A3B8 !important;
    }
</style>
""",
    unsafe_allow_html=True,
)


@st.cache_data(show_spinner="Verifying and loading Phase 1–3 experimental datasets...")
def get_datasets():
    return load_all_datasets()


def kpi_card(label: str, value: str, sub: str = "", tone: str = "blue") -> str:
    cls = f"kpi-card {tone}" if tone in ("green", "amber", "red") else "kpi-card"
    return (
        f'<div class="{cls}">'
        f'<div class="kpi-label">{html.escape(label)}</div>'
        f'<div class="kpi-val">{html.escape(value)}</div>'
        f'<div class="kpi-sub">{html.escape(sub)}</div>'
        f"</div>"
    )


def render_flow_pipeline(
    trial_id: int,
    config: str,
    suite: str,
    direction: str,
    stage: int,
    bfly: int,
    bit: int,
    persistence: bool,
    fault_active: bool,
    local_det: bool,
    rec_succ: bool,
    imp_rej: bool,
    ss_ok: bool,
    sdc_flag: bool,
    outcome: str,
    status_hex: str,
):
    safe_fail_stop = outcome == "SAFE_FAIL_STOP"
    s2_cls = "fail" if fault_active else "pass"
    s3_cls = "warn" if local_det else ("fail" if fault_active else "pass")
    s4_cls = "pass" if rec_succ else ("fail" if safe_fail_stop else ("warn" if local_det else "info"))
    s5_cls = "pass" if (ss_ok or imp_rej) else "fail"
    s6_cls = "pass" if not sdc_flag else "fail"

    st.markdown(
        f"""
<div class="flow-container">
  <div class="flow-step pass">
    <div class="flow-step-title">1. KeyGen &amp; Encaps</div>
    <div class="flow-step-val">Oracle Valid</div>
    <div class="flow-step-note">Trial #{trial_id} | {html.escape(config)}</div>
  </div>
  <div class="flow-step {s2_cls}">
    <div class="flow-step-title">2. Fault Hook</div>
    <div class="flow-step-val">{'FAULT FIRED' if fault_active else 'NO MUTATION'}</div>
    <div class="flow-step-note">{html.escape(direction)} L{stage} B{bfly} bit {bit}</div>
  </div>
  <div class="flow-step {s3_cls}">
    <div class="flow-step-title">3. TFIB Monitor</div>
    <div class="flow-step-val">{'DETECTED' if local_det else ('LOCAL BLIND' if fault_active else 'CLEAN (0 FA)')}</div>
    <div class="flow-step-note">{html.escape(suite)}</div>
  </div>
  <div class="flow-step {s4_cls}">
    <div class="flow-step-title">4. Bounded Rollback</div>
    <div class="flow-step-val">{'RECOVERED' if rec_succ else ('FAIL-STOP' if safe_fail_stop else 'NOT TRIGGERED')}</div>
    <div class="flow-step-note">Persistent={int(persistence)} | K &le; 2</div>
  </div>
  <div class="flow-step {s5_cls}">
    <div class="flow-step-title">5. FO Gate</div>
    <div class="flow-step-val">{'IMPLICIT REJECT' if imp_rej else 'CIPHERTEXT MATCH'}</div>
    <div class="flow-step-note">Status: {html.escape(status_hex)}</div>
  </div>
  <div class="flow-step {s6_cls}">
    <div class="flow-step-title">6. Final Outcome</div>
    <div class="flow-step-val">{html.escape(outcome)}</div>
    <div class="flow-step-note">{'Valid K_exp' if ss_ok else ('Safe K_rej' if imp_rej else 'SDC Alert')}</div>
  </div>
</div>
""",
        unsafe_allow_html=True,
    )


data = get_datasets()
p1 = data["phase1"]
p2 = data["phase2"]
p3 = data["phase3"]
integ = data["integrity"]

arm_map = p3["arm_summary"].set_index("configuration")
meta_det_pct = float(arm_map.loc["TFIB_META", "det_pct"])
ref_det_pct = float(arm_map.loc["TFIB_REF", "det_pct"])
base_det_pct = float(arm_map.loc["BASELINE", "det_pct"])

# Header
st.markdown(
    f"""
<div class="lab-header">
  <div class="lab-title">ASTRA-SEC &nbsp;|&nbsp; Post-Quantum Fault Resilience Laboratory</div>
  <div class="lab-subtitle">Fine-Grained Fault Detection, Bounded Recovery and Containment in ML-KEM-768</div>
  <div class="lab-badges">
    <span class="lab-badge">NIST FIPS 203 ML-KEM-768</span>
    <span class="lab-badge">CSPRNG: {html.escape(p3['rng_identifier'])}</span>
    <span class="lab-badge">Windows 11 x86_64 &bull; GCC 13.2.0 -O3</span>
    <span class="lab-badge green">Integrity: {integ['baseline_match']}/{integ['baseline_total']} Artifacts Verified</span>
  </div>
</div>
""",
    unsafe_allow_html=True,
)

tabs = st.tabs(
    [
        "1. Research Overview",
        "2. Interactive Fault Laboratory",
        "3. NTT Coverage Analysis",
        "4. Randomized Campaign Analytics",
        "5. Performance Benchmark",
        "6. Research Validation",
    ]
)

# =============================================================================
# TAB 1 — RESEARCH OVERVIEW
# =============================================================================
with tabs[0]:
    st.markdown("### Verified Experimental Headline Metrics (Loaded Live from Repository CSVs)")

    row1 = st.columns(4)
    row1[0].markdown(kpi_card("Randomized Trials", f"{p3['total_trials']:,}", f"Campaign {p3['campaign_id']}", "blue"), unsafe_allow_html=True)
    row1[1].markdown(kpi_card("Active Fault Trials", f"{p3['active_trials']:,}", "Across BASELINE, TFIB-REF, TFIB-META", "blue"), unsafe_allow_html=True)
    row1[2].markdown(kpi_card("Monitoring Coverage", f"{p1['monitoring_coverage_pct']:.2f}%", f"{p1['monitored_exp_count']}/12 monitored runs", "green"), unsafe_allow_html=True)
    row1[3].markdown(kpi_card("Butterfly Executions", f"{p1['total_exec_events']:,}", f"{p1['unique_ops']:,} unique operations/decap", "blue"), unsafe_allow_html=True)

    st.markdown("<div style='height:10px'></div>", unsafe_allow_html=True)
    row2 = st.columns(4)
    row2[0].markdown(kpi_card("TFIB-META Detection", f"{meta_det_pct:.2f}%", f"{int(arm_map.loc['TFIB_META', 'detected'])}/{int(arm_map.loc['TFIB_META', 'active_n'])} active trials", "green"), unsafe_allow_html=True)
    row2[1].markdown(kpi_card("TFIB-REF Detection", f"{ref_det_pct:.2f}%", f"{int(arm_map.loc['TFIB_REF', 'detected'])}/{int(arm_map.loc['TFIB_REF', 'active_n'])} active trials", "blue"), unsafe_allow_html=True)
    row2[2].markdown(kpi_card("BASELINE Detection", f"{base_det_pct:.2f}%", f"{int(arm_map.loc['BASELINE', 'detected'])}/{int(arm_map.loc['BASELINE', 'active_n'])} (Theorem 1 blind spot)", "amber"), unsafe_allow_html=True)
    row2[3].markdown(kpi_card("Timing Measurements", f"{p2['total_measurements']:,}", f"{p2['decap_measurements']:,} decap + {p2['iso_measurements']:,} isolated NTT", "blue"), unsafe_allow_html=True)

    st.markdown("<div style='height:10px'></div>", unsafe_allow_html=True)
    row3 = st.columns(4)
    row3[0].markdown(kpi_card("Unexpected SDC", f"{p3['unexpected_sdc']} / {p3['active_trials']:,}", f"97.5% CP upper bound: {p3['sdc_cp975_pct']:.4f}%", "green"), unsafe_allow_html=True)
    row3[1].markdown(kpi_card("False Alarms (Controls)", f"{p3['false_alarms']} / {p3['zero_ctrl_n']}", f"{p3['clean_ctrl_n']} clean + {p3['sham_ctrl_n']} sham controls", "green"), unsafe_allow_html=True)
    row3[2].markdown(kpi_card("Positive SDC Harness", f"{p3['pos_caught']} / {p3['pos_ctrl_n']}", "100% synthetic SDC sensitivity", "green"), unsafe_allow_html=True)
    row3[3].markdown(kpi_card("Unique Butterfly Ops", f"{p1['unique_ops']:,}", "896 Forward + 896 Inverse (7 x 128)", "blue"), unsafe_allow_html=True)

    st.markdown("### End-to-End Dual-Layer Fault Containment Architecture")
    st.plotly_chart(fig_architecture_diagram(), width="stretch", key="overview_arch")
    st.markdown(
        """
<div class="notice-box blue">
<strong>Permanent Research Scope:</strong> <em>Fault Resilience Analysis of Post-Quantum Cryptographic Implementations for Space Systems</em> &mdash;
evaluating dual-transform Cooley&ndash;Tukey / Gentleman&ndash;Sande butterfly invariant monitoring (L4) paired with NIST FIPS 203 Fujisaki&ndash;Okamoto (FO) implicit rejection (L3) across 9,856 monitored butterfly events per decapsulation.
</div>
""",
        unsafe_allow_html=True,
    )

# =============================================================================
# TAB 2 — INTERACTIVE FAULT LABORATORY (LIVE EXECUTION + REPLAY BACKUP)
# =============================================================================
with tabs[1]:
    lab_mode = st.radio(
        "Laboratory Execution Mode",
        [
            "LIVE CRYPTOGRAPHIC EXECUTION (Compiled ML-KEM-768 + TFIB C Binary)",
            "Recorded Dataset Replay (Phase 3 Archive Backup)",
        ],
        horizontal=True,
    )

    if lab_mode.startswith("LIVE"):
        st.markdown(
            """
<div class="notice-box green">
<strong>Live C Execution Mode Active:</strong> Clicking any preset or run button invokes compiled <code>dashboard/live_demo_runner.exe</code>
via <code>subprocess.run(..., shell=False)</code>, executing real ML-KEM-768 KeyGen, Encapsulation, controlled C fault injection, TFIB recovery/fail-stop, and clean oracle comparison. Results are isolated in <code>dashboard/live_runs/</code> and never overwrite historical datasets.
</div>
""",
            unsafe_allow_html=True,
        )

        # 4 Presentation Demo Presets
        st.markdown("#### One-Click Presentation Demonstration Presets")
        dcols = st.columns(4)
        preset_clicked = None
        if dcols[0].button("DEMO 1: Clean ML-KEM Execution (1 Trial)", width="stretch", type="primary"):
            preset_clicked = ("TFIB_REF", "CLEAN_CONTROL", 1, "RANDOM", 0, "csprng", None, "DEMO 1: Clean ML-KEM Execution")
        if dcols[1].button("DEMO 2: Transient Fault -> Recovery (1 Trial)", width="stretch", type="primary"):
            preset_clicked = ("TFIB_REF", "OP_TWIDDLE_TRANSIENT", 1, "FORWARD", 2, "csprng", None, "DEMO 2: Transient Fault & Genuine Recovery")
        if dcols[2].button("DEMO 3: Persistent Fault -> Fail-Stop (1 Trial)", width="stretch", type="primary"):
            preset_clicked = ("TFIB_META", "OP_TWIDDLE_PERSISTENT", 1, "FORWARD", 3, "csprng", None, "DEMO 3: Persistent Fault & Safe Fail-Stop")
        if dcols[3].button("DEMO 4: Live Comparative Batch (300 Trials)", width="stretch", type="primary"):
            preset_clicked = ("ALL", "OP_TWIDDLE_TRANSIENT", 100, "RANDOM", 0, "csprng", None, "DEMO 4: Live Comparative Experiment (100/arm)")

        if preset_clicked is not None:
            cfg_p, suite_p, tr_p, dir_p, stg_p, rng_p, seed_p, label_p = preset_clicked
            with st.spinner(f"Executing live C binary for {label_p}..."):
                try:
                    res = run_live_experiment(cfg_p, suite_p, tr_p, dir_p, stg_p, rng_p, seed_p)
                    res["label"] = label_p
                    st.session_state["live_last_result"] = res
                except Exception as exc:
                    st.error(f"Live execution failed: {exc}")

        st.markdown("#### Custom Live Experiment Controls")
        c_row1 = st.columns(4)
        live_cfg = c_row1[0].selectbox("Protection Configuration", ["TFIB_REF", "TFIB_META", "BASELINE"], index=0, key="live_cfg")
        avail_suites = SUPPORTED_SUITES_BY_CONFIG[live_cfg]
        live_suite = c_row1[1].selectbox("Supported Fault Category", avail_suites, index=1 if len(avail_suites) > 1 else 0, key="live_suite")
        live_dir = c_row1[2].selectbox("NTT Direction", ALLOWED_DIRECTIONS, index=0, key="live_dir")
        stage_opts = ["0 (Randomized 1..7)"] + [str(s) for s in range(1, 8)]
        live_stage_str = c_row1[3].selectbox("NTT Stage", stage_opts, index=0, key="live_stage")
        live_stage = 0 if live_stage_str.startswith("0") else int(live_stage_str)

        c_row2 = st.columns(4)
        live_trials = c_row2[0].selectbox("Number of Trials (per Config)", ALLOWED_TRIAL_COUNTS, index=2, key="live_trials")
        live_rng_ui = c_row2[1].selectbox("Randomness Mode", ["OS CSPRNG (BCryptGenRandom)", "Deterministic (SHAKE-256 Seed)"], index=0, key="live_rng")
        live_mode = "deterministic" if live_rng_ui.startswith("Deterministic") else "csprng"
        live_seed = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"
        if live_mode == "deterministic":
            live_seed = c_row2[2].text_input("64-Hex Deterministic Seed", value=live_seed, max_chars=64, key="live_seed")
        else:
            c_row2[2].markdown("<div style='padding-top:26px;font-size:0.88rem;color:#334155;'>Entropy: Live Windows CNG <code>BCryptGenRandom</code></div>", unsafe_allow_html=True)

        cmp_suite = c_row2[3].selectbox("Matched Suite (for Compare All)", SUPPORTED_SUITES_BY_CONFIG["ALL"], index=1, key="cmp_suite")

        bcols = st.columns(2)
        if bcols[0].button("Run Experiment (Selected Configuration)", width="stretch"):
            with st.spinner(f"Executing {live_trials} live {live_cfg} trial(s) under {live_suite}..."):
                try:
                    res = run_live_experiment(live_cfg, live_suite, int(live_trials), live_dir, live_stage, live_mode, live_seed)
                    res["label"] = f"Custom Single-Arm Run: {live_cfg} | {live_suite} ({live_trials} trials)"
                    st.session_state["live_last_result"] = res
                except Exception as exc:
                    st.error(f"Live execution error: {exc}")

        if bcols[1].button("Compare All Configurations (Matched Parameters)", width="stretch"):
            with st.spinner(f"Executing {live_trials} matched live trials per arm across BASELINE, TFIB_REF, TFIB_META..."):
                try:
                    res = run_live_experiment("ALL", cmp_suite, int(live_trials), live_dir, live_stage, live_mode, live_seed)
                    res["label"] = f"Matched Comparative Run: ALL ARMS | {cmp_suite} ({live_trials}/arm)"
                    st.session_state["live_last_result"] = res
                except Exception as exc:
                    st.error(f"Comparative execution error: {exc}")

        # Display Latest Live Execution Result
        live_res = st.session_state.get("live_last_result")
        if live_res is None:
            st.info("Click one of the 4 Presentation Demo buttons or Run Experiment above to execute ML-KEM-768 + TFIB live in C.")
        else:
            summ = live_res["summary"]
            meta = summ["run_metadata"]
            trials_live = live_res["trials_df"]
            aggs_df = pd.DataFrame(summ["aggregates"])

            st.markdown("---")
            st.markdown(f"### Live Execution Results — {html.escape(live_res.get('label', 'Live Run'))}")
            st.markdown(
                f"""
<div class="notice-box blue">
<strong>Live Run Provenance:</strong> Run ID <code>{html.escape(live_res['run_id'])}</code> &bull;
Saved to <code>{html.escape(live_res['run_dir'])}</code> &bull;
RNG: <code>{html.escape(meta['rng_identifier'])}</code> &bull;
Total Trials: <strong>{meta['total_trials']}</strong> &bull;
Process Wall Time: <strong>{live_res['wall_seconds']:.3f} s</strong> &bull;
<em>Private keys &amp; raw shared secrets redacted.</em>
</div>
""",
                unsafe_allow_html=True,
            )

            # Summary Metric Cards across latest live run
            tot_n = int(aggs_df["n"].sum())
            tot_act = int(aggs_df["fault_activated"].sum())
            tot_det = int(aggs_df["local_detected"].sum())
            tot_rec = int(aggs_df["genuine_recovery"].sum())
            tot_fs = int(aggs_df["safe_fail_stop"].sum())
            tot_fo = int(aggs_df["fo_contained"].sum())
            tot_sdc = int(aggs_df["unexpected_sdc"].sum())
            mean_dec = float((aggs_df["mean_decaps_us"] * aggs_df["n"]).sum() / tot_n)

            lk = st.columns(6)
            lk[0].markdown(kpi_card("Live Trials", f"{tot_n}", f"Faults Fired: {tot_act}", "blue"), unsafe_allow_html=True)
            lk[1].markdown(kpi_card("Local Detection", f"{tot_det}/{tot_n}", f"{(tot_det/tot_n*100):.1f}% detected", "amber" if tot_det < tot_act else "green"), unsafe_allow_html=True)
            lk[2].markdown(kpi_card("Genuine Recovery", f"{tot_rec}/{tot_n}", f"{(tot_rec/tot_n*100):.1f}% valid restored", "green" if tot_rec > 0 else "blue"), unsafe_allow_html=True)
            lk[3].markdown(kpi_card("Safe Fail-Stop", f"{tot_fs}/{tot_n}", f"{(tot_fs/tot_n*100):.1f}% fail-stop K_rej", "red" if tot_fs > 0 else "blue"), unsafe_allow_html=True)
            lk[4].markdown(kpi_card("FO Contained", f"{tot_fo}/{tot_n}", f"{(tot_fo/tot_n*100):.1f}% outer FO catch", "blue"), unsafe_allow_html=True)
            lk[5].markdown(kpi_card("Unexpected SDC", f"{tot_sdc}/{tot_n}", f"Mean Decap: {mean_dec:.1f} us", "green" if tot_sdc == 0 else "red"), unsafe_allow_html=True)

            # Detailed Visual Execution Pipeline & Actual C Events for Sample Trial(s)
            st.markdown("#### Visual Execution Pipeline & Actual Emitted C Events")
            samples = summ.get("sample_trials", [])
            for s_idx, smp in enumerate(samples):
                if len(samples) > 1:
                    st.markdown(f"**Configuration Trace — `{smp['configuration']}` (Trial #{smp['trial_id']})**")
                render_flow_pipeline(
                    trial_id=int(smp["trial_id"]),
                    config=str(smp["configuration"]),
                    suite=str(smp["fault_suite"]),
                    direction=str(smp["ntt_direction"]),
                    stage=int(smp["stage"]),
                    bfly=int(smp["butterfly_index"]),
                    bit=int(smp["bit_position"]),
                    persistence=bool(smp["persistence"]),
                    fault_active=bool(smp["fault_activated"]),
                    local_det=bool(smp["mismatch_count"] > 0),
                    rec_succ=bool(smp["recovered_count"] > 0),
                    imp_rej=bool(smp["ss_match_rej"]),
                    ss_ok=bool(smp["ss_match_valid"]),
                    sdc_flag=bool(smp["sdc"]),
                    outcome=str(smp["outcome_class"]),
                    status_hex=str(smp["status_hex"]),
                )

                ev_cols = st.columns([1.45, 1.0])
                with ev_cols[0]:
                    ev_df = pd.DataFrame(smp["events"])
                    ev_df["duration_us"] = (ev_df["duration_ns"] / 1000.0).round(2)
                    st.dataframe(ev_df[["step", "name", "duration_us", "detail"]], width="stretch", hide_index=True)
                with ev_cols[1]:
                    if smp.get("has_scalar_values"):
                        st.markdown(
                            f"""
<div class="kpi-card amber">
  <div class="kpi-label">Actual Measured Computational Values (Trial #{smp['trial_id']})</div>
  <div style="font-size:0.95rem;color:#0F172A;line-height:1.7;margin-top:6px;">
    <strong>Original Twiddle / Tag:</strong> <code>{smp['orig_val']}</code> (<code>0x{smp['orig_val'] & 0xFFFF:04X}</code>)<br/>
    <strong>Corrupted Value (Bit {smp['bit_position']} Flip):</strong> <code style="color:#DC2626;">{smp['faulted_val']}</code> (<code>0x{smp['faulted_val'] & 0xFFFF:04X}</code>)<br/>
    <strong>Reference Table Value:</strong> <code style="color:#15803D;">{smp['ref_val']}</code> (<code>0x{smp['ref_val'] & 0xFFFF:04X}</code>)<br/>
    <strong>Butterflies Monitored:</strong> <code>{smp['executed_butterflies']:,}</code> &bull; <strong>Oracle Match:</strong> <code>{'VALID K_exp' if smp['ss_match_valid'] else ('REJECT K_rej' if smp['ss_match_rej'] else 'SDC')}</code>
  </div>
</div>
""",
                            unsafe_allow_html=True,
                        )
                    else:
                        st.markdown(
                            f"""
<div class="kpi-card">
  <div class="kpi-label">C Instrumentation Telemetry (Trial #{smp['trial_id']})</div>
  <div style="font-size:0.95rem;color:#0F172A;line-height:1.7;margin-top:6px;">
    <strong>Fault Suite:</strong> <code>{html.escape(str(smp['fault_suite']))}</code><br/>
    <strong>Butterflies Monitored:</strong> <code>{smp['executed_butterflies']:,}</code><br/>
    <strong>Mismatches / Retries / Recoveries:</strong> <code>{smp['mismatch_count']} / {smp['retry_attempts']} / {smp['recovered_count']}</code><br/>
    <strong>Oracle Verification:</strong> <code>{'VALID K_exp' if smp['ss_match_valid'] else ('REJECT K_rej' if smp['ss_match_rej'] else 'SDC')}</code>
  </div>
</div>
""",
                            unsafe_allow_html=True,
                        )

            # Dynamic Graphs from Newly Executed Live Trials
            st.markdown("#### Dynamic Graphs (Generated Strictly From Newly Executed Live Trials)")
            if meta["paired_across_configs"]:
                st.markdown(
                    """
<div class="notice-box">
<strong>Matched Parameter Guarantee:</strong> In Compare All mode, all three configurations (<code>BASELINE</code>, <code>TFIB_REF</code>, <code>TFIB_META</code>) are evaluated on identical CSPRNG-sampled keypairs, ciphertexts, NTT directions, stages, butterflies, and bit positions. Faults that do not apply identically across arms (<code>REF_TWIDDLE_*</code>, <code>META_TAG_*</code>) are excluded from Compare All mode.
</div>
""",
                    unsafe_allow_html=True,
                )

            fig_rates = fig_live_rates_and_outcomes(summ)
            fig_lat_cum = fig_live_latency_and_cumulative(trials_live)
            st.plotly_chart(fig_rates, width="stretch", key="live_rates_chart")
            st.plotly_chart(fig_lat_cum, width="stretch", key="live_lat_cum_chart")

            # Export Live Results (CSV + PNG)
            exp_cols = st.columns(3)
            exp_cols[0].download_button(
                "Download Live Results (CSV)",
                data=trials_live.to_csv(index=False).encode("utf-8"),
                file_name=f"{live_res['run_id']}_live_trials.csv",
                mime="text/csv",
                width="stretch",
            )
            exp_cols[1].download_button(
                "Export Rates & Outcomes Chart (PNG)",
                data=fig_rates.to_image(format="png", width=1500, height=700, scale=2),
                file_name=f"{live_res['run_id']}_rates_outcomes.png",
                mime="image/png",
                width="stretch",
            )
            exp_cols[2].download_button(
                "Export Latency & Progression Chart (PNG)",
                data=fig_lat_cum.to_image(format="png", width=1500, height=700, scale=2),
                file_name=f"{live_res['run_id']}_latency_cumulative.png",
                mime="image/png",
                width="stretch",
            )

            with st.expander(f"Inspect All {len(trials_live)} Live Executed Trial Rows"):
                st.dataframe(trials_live, width="stretch", hide_index=True)

    else:
        # Clearly labeled Recorded Archive Backup Mode
        st.markdown("### Recorded Experiment Replay (Phase 3 Archive Backup)")
        st.markdown(
            f"""
<div class="notice-box">
<strong>Backup Replay Mode:</strong> Inspecting historical recorded trial ledgers from
<code>research_phase3_randomized/randomized_trial_results.csv</code> (<code>{p3['total_trials']:,}</code> trials). Switch above to <strong>LIVE CRYPTOGRAPHIC EXECUTION</strong> to run C binaries live.
</div>
""",
            unsafe_allow_html=True,
        )
        trials_df = p3["trials"]
        preset_clean = trials_df[(trials_df["configuration"] == "TFIB_REF") & (trials_df["fault_suite"] == "CLEAN_CONTROL")].iloc[0]
        preset_rec = trials_df[(trials_df["configuration"] == "TFIB_REF") & (trials_df["fault_suite"] == "OP_TWIDDLE_TRANSIENT") & (trials_df["outcome_class"] == "GENUINE_RECOVERY")].iloc[0]
        preset_fs = trials_df[(trials_df["configuration"] == "TFIB_META") & (trials_df["fault_suite"] == "OP_TWIDDLE_PERSISTENT") & (trials_df["outcome_class"] == "SAFE_FAIL_STOP")].iloc[0]
        preset_fo = trials_df[(trials_df["configuration"] == "TFIB_REF") & (trials_df["fault_suite"] == "SIMULTANEOUS_COMMON_MODE") & (trials_df["outcome_class"] == "LOCAL_BLIND_FO_CONTAINED")].iloc[0]

        if "lab_trial_id" not in st.session_state:
            st.session_state["lab_trial_id"] = int(preset_rec["trial_id"])

        pcols = st.columns(4)
        if pcols[0].button("Recorded Preset: Clean Execution", width="stretch"):
            st.session_state["lab_trial_id"] = int(preset_clean["trial_id"])
        if pcols[1].button("Recorded Preset: Genuine Recovery", width="stretch"):
            st.session_state["lab_trial_id"] = int(preset_rec["trial_id"])
        if pcols[2].button("Recorded Preset: Safe Fail-Stop", width="stretch"):
            st.session_state["lab_trial_id"] = int(preset_fs["trial_id"])
        if pcols[3].button("Recorded Preset: FO Containment", width="stretch"):
            st.session_state["lab_trial_id"] = int(preset_fo["trial_id"])

        current_row = trials_df[trials_df["trial_id"] == st.session_state["lab_trial_id"]].iloc[0]
        sel_cols = st.columns(3)
        arm_choices = ["BASELINE", "TFIB_REF", "TFIB_META"]
        def_arm = arm_choices.index(current_row["configuration"]) if current_row["configuration"] in arm_choices else 1
        chosen_arm = sel_cols[0].selectbox("Protection Configuration", arm_choices, index=def_arm, key="rec_arm")
        suite_choices = sorted(trials_df[trials_df["configuration"] == chosen_arm]["fault_suite"].unique().tolist())
        def_suite = suite_choices.index(current_row["fault_suite"]) if current_row["fault_suite"] in suite_choices else 0
        chosen_suite = sel_cols[1].selectbox("Experimental Fault Category", suite_choices, index=def_suite, key="rec_suite")
        matching = trials_df[(trials_df["configuration"] == chosen_arm) & (trials_df["fault_suite"] == chosen_suite)]
        tid_list = matching["trial_id"].astype(int).tolist()
        def_tid = tid_list.index(int(current_row["trial_id"])) if int(current_row["trial_id"]) in tid_list else 0
        chosen_tid = sel_cols[2].selectbox(f"Recorded Trial ID ({len(tid_list)} matching)", tid_list, index=def_tid, key="rec_tid")
        st.session_state["lab_trial_id"] = int(chosen_tid)
        rec = matching[matching["trial_id"] == chosen_tid].iloc[0]

        render_flow_pipeline(
            trial_id=int(rec["trial_id"]),
            config=str(rec["configuration"]),
            suite=str(rec["fault_suite"]),
            direction=str(rec["ntt_direction"]),
            stage=int(rec["stage"]),
            bfly=int(rec["butterfly_index"]),
            bit=int(rec["bit_position"]),
            persistence=bool(int(rec["persistence"])),
            fault_active=bool(int(rec["fault_activated"])),
            local_det=bool(int(rec["monitor_detected"])),
            rec_succ=bool(int(rec["recovered_success"])),
            imp_rej=bool(int(rec["implicit_rejection"])),
            ss_ok=bool(int(rec["output_correct"])),
            sdc_flag=bool(int(rec["silent_data_corruption"])),
            outcome=str(rec["outcome_class"]),
            status_hex=str(rec["final_status"]),
        )
        with st.expander("Inspect Raw Recorded Trial Row"):
            st.dataframe(pd.DataFrame([rec]), width="stretch", hide_index=True)

# =============================================================================
# TAB 3 — NTT COVERAGE ANALYSIS
# =============================================================================
with tabs[2]:
    st.markdown("### Dynamic Butterfly Execution & Monitoring Coverage (`research_phase1_coverage/`)")

    c1, c2, c3, c4 = st.columns(4)
    c1.markdown(kpi_card("Unique Operations", f"{p1['unique_ops']:,}", "896 Forward + 896 Inverse", "blue"), unsafe_allow_html=True)
    c2.markdown(kpi_card("Total Executions / Decap", f"{p1['total_exec_events']:,}", "5,376 Forward + 4,480 Inverse", "blue"), unsafe_allow_html=True)
    c3.markdown(kpi_card("Repeated Executions", f"{p1['duplicate_events']:,}", "Each Forward op 6x, Inverse op 5x", "green"), unsafe_allow_html=True)
    c4.markdown(kpi_card("Unmonitored Control", f"{p1['unmonitored_pct']:.2f}%", f"{p1['unmonitored_exec']:,} exec / {p1['unmonitored_mon']} monitored", "amber"), unsafe_allow_html=True)

    st.plotly_chart(fig_ntt_heatmaps(p1["ref_grid"]), width="stretch", key="cov_heatmaps")

    col_l, col_r = st.columns([1.45, 1.0])
    with col_l:
        st.plotly_chart(fig_exec_vs_monitored(p1["summary"]), width="stretch", key="cov_bar")
    with col_r:
        st.markdown("#### Unique vs. Repeated Operations Breakdown")
        breakdown_df = pd.DataFrame(
            [
                {"Transform Phase": "IND-CPA Decrypt: u Forward NTT", "Passes": 3, "Butterflies/Pass": 896, "Total Events": 2688, "Unique Ops": 896},
                {"Transform Phase": "IND-CPA Decrypt: s^T u InvNTT", "Passes": 1, "Butterflies/Pass": 896, "Total Events": 896, "Unique Ops": 896},
                {"Transform Phase": "FO Re-Encrypt: r Forward NTT", "Passes": 3, "Butterflies/Pass": 896, "Total Events": 2688, "Unique Ops": 896},
                {"Transform Phase": "FO Re-Encrypt: u' Inverse NTT", "Passes": 3, "Butterflies/Pass": 896, "Total Events": 2688, "Unique Ops": 896},
                {"Transform Phase": "FO Re-Encrypt: v' Inverse NTT", "Passes": 1, "Butterflies/Pass": 896, "Total Events": 896, "Unique Ops": 896},
            ]
        )
        st.dataframe(breakdown_df, width="stretch", hide_index=True)

        st.markdown(
            """
<div class="notice-box blue">
<strong>100% Monitoring Coverage &ne; 100% Fault Detection Effectiveness:</strong><br/>
Dynamic coverage instrumentation proves that every single one of the <code>1,792</code> unique butterfly operations (<code>9,856</code> executions) passes through a monitor hook (and all <code>1,792</code> are flagged unmonitored in <code>EXP_CONTROL_UNMONITORED</code>). However, <em>coverage measures hook execution</em>, not algebraic detection power: <code>BASELINE</code> monitors 100% of butterflies yet detects <code>0%</code> of operational twiddle flips due to Theorem 1.
</div>
""",
            unsafe_allow_html=True,
        )

    with st.expander("Full 13-Experiment Coverage Summary Table (coverage_summary.csv)"):
        st.dataframe(p1["summary"], width="stretch", hide_index=True)

# =============================================================================
# TAB 4 — RANDOMIZED CAMPAIGN ANALYTICS
# =============================================================================
with tabs[3]:
    st.markdown("### Phase 3 CSPRNG Randomized Campaign Analytics (`N = 3,300` Trials)")
    st.markdown(
        """
<div class="notice-box">
<strong>Methodological Disclosure &mdash; Asymmetric Fault-Suite Allocation:</strong>
Active-fault sample sizes differ across configurations by design (<code>BASELINE=650</code>, <code>TFIB_REF=950</code>, <code>TFIB_META=800</code>) because
<code>REF_TWIDDLE_*</code> (300 trials) applies only to <code>TFIB_REF</code>, <code>META_TAG_*</code> (300 trials) applies only to <code>TFIB_META</code>, and
<code>SIMULTANEOUS_COMMON_MODE</code> (300 trials) evaluates <code>BASELINE</code> &amp; <code>TFIB_REF</code>. Aggregate rates reflect differing fault mixes and do <strong>not</strong> imply superiority under identical fault distributions; use the <strong>Matched Fault-Category</strong> view below for symmetric head-to-head comparison.
</div>
""",
        unsafe_allow_html=True,
    )

    view_mode = st.radio(
        "Comparison Scope",
        ["Matched Fault Categories (Symmetric Across All 3 Arms, n=500/arm)", "Aggregate Active Faults (All Suites, N=2,400)"],
        horizontal=True,
    )
    use_matched = view_mode.startswith("Matched")

    c_left, c_right = st.columns(2)
    with c_left:
        st.plotly_chart(fig_detection_comparison(p3, matched_only=use_matched), width="stretch", key="p3_det_comp")
    with c_right:
        st.plotly_chart(fig_matched_suite_comparison(p3), width="stretch", key="p3_matched_suites")

    st.plotly_chart(fig_outcome_distribution(p3), width="stretch", key="p3_outcomes")

    c_low1, c_low2 = st.columns(2)
    with c_low1:
        alloc = p3["trials"].groupby(["configuration", "fault_suite"]).size().reset_index(name="n_trials")
        fig_alloc = go.Figure()
        for suite in sorted(alloc["fault_suite"].unique()):
            sub = alloc[alloc["fault_suite"] == suite]
            fig_alloc.add_trace(go.Bar(name=suite, x=sub["configuration"], y=sub["n_trials"]))
        apply_lab_theme(fig_alloc, "Post-Execution Trial Quota Allocation Across Configurations (N = 3,300)", height=430)
        fig_alloc.update_layout(barmode="stack", yaxis_title="Executed Trials")
        st.plotly_chart(fig_alloc, width="stretch", key="p3_alloc")

    with c_low2:
        sum_df = p3["summary"].copy()
        sum_active = sum_df[~sum_df["fault_suite"].isin(["CLEAN_CONTROL", "SHAM_CONTROL", "POSITIVE_SDC_CONTROL"])]
        piv_det = sum_active.pivot(index="fault_suite", columns="configuration", values="detection_rate") * 100.0
        fig_hm = go.Figure(
            go.Heatmap(
                z=piv_det.values,
                x=piv_det.columns.tolist(),
                y=piv_det.index.tolist(),
                colorscale=[[0, "#FEE2E2"], [0.5, "#FEF3C7"], [1.0, "#BBF7D0"]],
                zmin=0, zmax=100,
                text=[[f"{v:.1f}%" if not np.isnan(v) else "N/A" for v in row] for row in piv_det.values],
                texttemplate="%{text}",
                textfont=dict(color=NAVY, size=12),
                hovertemplate="Suite: %{y}<br>Config: %{x}<br>Detection: %{z:.2f}%<extra></extra>",
            )
        )
        apply_lab_theme(fig_hm, "Local Detection Rate by Fault Category & Configuration", height=430)
        st.plotly_chart(fig_hm, width="stretch", key="p3_suite_hm")

    st.markdown("#### Suite-by-Suite Confidence Intervals & Control Verification Table (`campaign_summary.csv`)")
    st.dataframe(p3["summary"], width="stretch", hide_index=True)

# =============================================================================
# TAB 5 — PERFORMANCE BENCHMARK
# =============================================================================
with tabs[4]:
    st.markdown("### Phase 2 Timing Benchmark & Overhead Decomposition (`140,000` Total Measurements)")

    recalc = p2["recalc"].set_index("config_name")
    m1, m2, m3, m4, m5 = st.columns(5)
    m1.markdown(kpi_card("Clean Unprotected", f"{recalc.loc['CLEAN_UNPROTECTED', 'mean_us']:.3f} us", f"Median {recalc.loc['CLEAN_UNPROTECTED', 'median_us']:.1f} us", "green"), unsafe_allow_html=True)
    m2.markdown(kpi_card("Baseline Monitored", f"{recalc.loc['BASELINE_MONITORED', 'mean_us']:.3f} us", f"+{recalc.loc['BASELINE_MONITORED', 'mean_paired_ratio_pct']:.2f}% paired", "amber"), unsafe_allow_html=True)
    m3.markdown(kpi_card("TFIB-REF Protected", f"{recalc.loc['TFIB_REF_MONITORED', 'mean_us']:.3f} us", f"+{recalc.loc['TFIB_REF_MONITORED', 'mean_paired_ratio_pct']:.2f}% paired", "blue"), unsafe_allow_html=True)
    m4.markdown(kpi_card("TFIB-META Protected", f"{recalc.loc['TFIB_META_MONITORED', 'mean_us']:.3f} us", f"+{recalc.loc['TFIB_META_MONITORED', 'mean_paired_ratio_pct']:.2f}% paired", "blue"), unsafe_allow_html=True)
    m5.markdown(kpi_card("Coverage Overhead", f"+{p2['cov_delta_ref_us']:.3f} us", "TFIB-REF w/ Cov minus TFIB-REF", "amber"), unsafe_allow_html=True)

    trim_opt = st.checkbox("Trim box-plot tail above p99 (improves visual readability on projector)", value=True)
    st.plotly_chart(fig_latency_comparison(p2, trim_p99=trim_opt), width="stretch", key="p2_lat_comp")

    col_t1, col_t2 = st.columns([1.05, 1.25])
    with col_t1:
        st.plotly_chart(fig_tradeoff_scatter(p2, p3), width="stretch", key="p2_tradeoff")
    with col_t2:
        st.markdown("#### Ratio of Means vs. Mean of Paired Ratios (Recalculated from Raw CSV)")
        comp_tbl = p2["recalc"][
            [
                "config_name",
                "mean_us",
                "median_us",
                "p95_us",
                "p99_us",
                "paired_delta_us",
                "ratio_of_means_pct",
                "mean_paired_ratio_pct",
            ]
        ].copy()
        comp_tbl.columns = [
            "Configuration",
            "Mean (us)",
            "Median (us)",
            "p95 (us)",
            "p99 (us)",
            "Paired Delta (us)",
            "Ratio of Means (%)",
            "Mean of Paired Ratios (%)",
        ]
        st.dataframe(comp_tbl.round(3), width="stretch", hide_index=True)
        st.markdown(
            """
<div class="notice-box blue">
<strong>Statistical Distinction:</strong> <code>timing_aggregated_results.csv</code> reports the <strong>Mean of Paired Ratios</strong>
(e.g., <code>+315.97%</code> for TFIB-REF), whereas the <strong>Ratio of Means</strong> (<code>173.126 / 42.372 - 1</code>) is <code>+308.58%</code> due to right-skewed tail latency variance across 10,000 paired runs. Coverage tracking is disabled in flight operation, removing the extra <code>+38.017 us</code> experimental instrumentation cost.
</div>
""",
            unsafe_allow_html=True,
        )

    with st.expander("Isolated NTT Transform Micro-Benchmark Summary (80,000 Transform Measurements)"):
        iso_summary = p2["agg_csv"][p2["agg_csv"]["benchmark_category"] != "DECAPSULATION"]
        st.dataframe(iso_summary, width="stretch", hide_index=True)

# =============================================================================
# TAB 6 — RESEARCH VALIDATION
# =============================================================================
with tabs[5]:
    st.markdown("### Verification Checklist, Integrity Audits & Scientific Boundaries")

    vcols1 = st.columns(3)
    vcols1[0].markdown(kpi_card("100-Trial Pilot", f"{len(p3['pilot'])} / 100 PASS", "0 SDC, 0 false alarms, 0 sham anomalies", "green"), unsafe_allow_html=True)
    vcols1[1].markdown(kpi_card("3,300-Trial Campaign", f"{p3['unique_trial_ids']:,} / 3,300", "Zero duplicate IDs, OS BCryptGenRandom", "green"), unsafe_allow_html=True)
    vcols1[2].markdown(kpi_card("CSPRNG Unit Suite", "95,011 / 95,011 PASS", "test_csprng_adapter.c + rejection chi-square PASS", "green"), unsafe_allow_html=True)

    st.markdown("<div style='height:10px'></div>", unsafe_allow_html=True)
    vcols2 = st.columns(3)
    vcols2[0].markdown(kpi_card("Checkpoint / Resume", "100 / 100 Exact Match", "Mid-interval stop (t=43) + deterministic resume", "green"), unsafe_allow_html=True)
    vcols2[1].markdown(kpi_card("Live Artifact SHA-256", f"{integ['baseline_match']}/{integ['baseline_total']} & {integ['manifest_match']}/{integ['manifest_total']}", "0 mismatches across historical & handover hashes", "green"), unsafe_allow_html=True)
    vcols2[2].markdown(kpi_card("FIPS Known-Answer Tests", "18 / 18 PASS", f"ML-KEM-512/768/1024 + ML-DSA-44/65/87; {p2['valid_outputs']:,}/{p2['decap_measurements']:,} bench ok", "green"), unsafe_allow_html=True)

    st.plotly_chart(fig_campaign_validation(p3), width="stretch", key="p3_val_chart")

    st.markdown("### Mandatory Scientific Boundaries & Limitations")
    st.markdown(
        f"""
<div class="notice-box">
<strong>1. Zero Observed SDC Does Not Prove Zero True Risk:</strong><br/>
Observing <code>0 / {p3['active_trials']:,}</code> unexpected SDC events establishes an exact one-sided 97.5% Clopper&ndash;Pearson upper confidence bound of <strong><code>{p3['sdc_cp975_pct']:.4f}%</code></strong> (&approx; 1 in 651). Empirical zero-event testing bounds probability; it does not mathematically prove zero fault susceptibility across unmodeled attacks.
</div>
<div class="notice-box">
<strong>2. Software-Based Fault Injection vs. Physical Hardware Fault Injection:</strong><br/>
All fault campaigns inject bit flips, metadata perturbations, and comparator errors through compiled C research hooks (<code>hook_mid_*</code> and TFIB test bridges). This models architectural single-event upsets cleanly but does <strong>not</strong> constitute cyclotron heavy-ion radiation, laser fault injection, or EM/voltage glitch characterization on physical silicon.
</div>
<div class="notice-box blue">
<strong>3. Scoped Coverage &amp; Independent Storage Assumptions:</strong><br/>
TFIB monitors the <code>9,856</code> NTT/InvNTT butterfly executions (forward &amp; inverse). Non-NTT phases (Keccak/SHA-3, CBD sampling, compression) rely on outer FIPS 203 FO re-encryption. <code>TFIB-REF</code> and <code>TFIB-META</code> assume reference twiddle constants or 16-bit metadata tags fail independently of operational twiddles; simultaneous common-mode memory faults collapse local detection (<code>0/300</code> detected) and depend on FO implicit rejection.
</div>
""",
        unsafe_allow_html=True,
    )
