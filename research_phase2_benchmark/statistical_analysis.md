# Statistical Analysis: Decapsulation Latency and Protection Overhead

**Project:** Fault Resilience Analysis of Post-Quantum Cryptographic Implementations for Space Systems  
**Module:** Phase 2 — Rigorous Timing and Overhead Distribution Analysis  
**Sample Count:** N = 10,000 paired iterations per configuration (60,000 total decapsulations)  
**Warm-Up:** 1,000 iterations per configuration prior to recording  
**Platform:** `11th Gen Intel(R) Core(TM) i7-1165G7 @ 2.80GHz` on `Windows-11-10.0.26300-SP0` (GCC 13.2.0, `-O3`)  
**Date:** November 10, 2026  

---

## 1. Summary of Decapsulation Execution Latencies

All timing measurements are reported in microseconds (us). Every iteration was executed as a randomized paired epoch over identical cryptographic inputs.

### Table 1.1: Complete Decapsulation Latency Statistics (N = 10,000)

| Configuration | Mean (us) | 95% CI (us) | Median (us) | Std Dev (us) | IQR (us) | Min (us) | Max (us) | p95 (us) | p99 (us) |
|:---|:---:|:---:|:---:|:---:|:---:|:---:|:---:|:---:|:---:|
| **CLEAN_UNPROTECTED** | **42.372** | [42.088, 42.656] | 39.200 | 14.489 | 3.600 | 33.000 | 402.800 | 67.105 | 88.203 |
| **BASELINE_MONITORED** | **142.195** | [140.577, 143.814] | 131.500 | 82.573 | 9.900 | 112.900 | 7318.500 | 235.310 | 311.805 |
| **TFIB_REF_MONITORED** | **173.126** | [171.671, 174.580] | 159.300 | 74.206 | 12.000 | 136.900 | 4983.100 | 294.500 | 405.506 |
| **TFIB_META_MONITORED** | **178.182** | [172.632, 183.733] | 161.500 | 283.187 | 12.200 | 138.900 | 27875.300 | 297.210 | 398.322 |
| **TFIB_REF_WITH_COVERAGE** | **211.143** | [209.599, 212.687] | 196.000 | 78.783 | 14.600 | 168.300 | 4916.700 | 349.100 | 453.905 |
| **TFIB_META_WITH_COVERAGE** | **212.645** | [210.736, 214.555] | 196.500 | 97.437 | 14.900 | 168.600 | 7663.100 | 353.505 | 454.903 |

---

## 2. Paired Overhead Analysis (Relative to CLEAN_UNPROTECTED)

Because configurations were evaluated within randomized epochs on identical (pk, sk, ct) inputs, systematic drift is controlled, enabling rigorous **paired sample analysis**:
$$\Delta_i = T_{\text{config}, i} - T_{\text{clean}, i}$$

### Table 2.1: Paired Overhead Metrics against Clean Reference (N = 10,000)

| Configuration | Mean Absolute Overhead (us) | 95% CI on Delta (us) | Median Delta (us) | Mean Relative Overhead (%) | 95% CI on Relative Overhead (%) |
|:---|:---:|:---:|:---:|:---:|:---:|
| **BASELINE_MONITORED** | **+99.823 us** | [98.247, 101.400] | +91.900 us | **+242.14%** | [238.64%, 245.64%] |
| **TFIB_REF_MONITORED** | **+130.754 us** | [129.365, 132.142] | +119.600 us | **+315.97%** | [312.96%, 318.98%] |
| **TFIB_META_MONITORED** | **+135.810 us** | [130.285, 141.334] | +121.800 us | **+324.73%** | [317.77%, 331.68%] |
| **TFIB_REF_WITH_COVERAGE** | **+168.771 us** | [167.308, 170.234] | +156.300 us | **+407.69%** | [405.36%, 410.01%] |
| **TFIB_META_WITH_COVERAGE** | **+170.273 us** | [168.432, 172.114] | +156.800 us | **+410.90%** | [408.12%, 413.69%] |

---

## 3. Overhead Decomposition: Protection vs. Coverage Instrumentation

- **Clean FIPS 203 Reference:** 42.372 us
- **TFIB-REF Protection Overhead:** +130.754 us (+315.97% over clean)
- **TFIB-META Protection Overhead:** +135.810 us (+324.73% over clean)
- **Dynamic Coverage Tracker Overhead:** +38.017 us (+21.96% over TFIB-REF)

### Key Takeaway:
- In production flight software, **coverage tracking is disabled** (`covtrk_set_enabled(false)`). The operational overhead of TFIB-REF is strictly **+315.97%** and TFIB-META is **+324.73%**.
- Dynamic coverage instrumentation adds **+38.017 us**, which is used solely during experimental auditing and campaign verification.

---

## 4. Isolated NTT Transform and Monitoring Micro-Benchmarks

Micro-benchmarking evaluates individual polynomial transforms (256 coefficients, 7 layers, 896 butterflies) in isolation:

### Table 4.1: Micro-Benchmark Latencies (N = 10,000 per transform)

| Transform Operation | Configuration | Mean Latency (ns) | 95% CI (ns) | Median (ns) | p95 (ns) | Per-Butterfly Cost (ns) |
|:---|:---|:---:|:---:|:---:|:---:|:---:|
| Forward NTT | CLEAN | **756.3 ns** | [744.8, 767.9] | 700.0 ns | 1000.0 ns | 0.84 ns / bfly |
| Forward NTT | BASELINE | **8732.9 ns** | [8647.6, 8818.2] | 8100.0 ns | 11600.0 ns | 9.75 ns / bfly |
| Forward NTT | REF | **11177.7 ns** | [11087.3, 11268.0] | 10400.0 ns | 15205.0 ns | 12.48 ns / bfly |
| Forward NTT | META | **11497.9 ns** | [11402.2, 11593.5] | 10800.0 ns | 15400.0 ns | 12.83 ns / bfly |
| Inverse NTT | CLEAN | **1077.6 ns** | [1063.4, 1091.8] | 1000.0 ns | 1400.0 ns | 1.20 ns / bfly |
| Inverse NTT | BASELINE | **8715.6 ns** | [8631.0, 8800.3] | 8200.0 ns | 11500.0 ns | 9.73 ns / bfly |
| Inverse NTT | REF | **11257.1 ns** | [11160.1, 11354.2] | 10500.0 ns | 15900.0 ns | 12.56 ns / bfly |
| Inverse NTT | META | **11230.0 ns** | [11132.4, 11327.6] | 10500.0 ns | 15305.0 ns | 12.53 ns / bfly |

---
*Certified by Antigravity AI Engineering Assistant. All data computed directly from raw per-iteration CSV.*
