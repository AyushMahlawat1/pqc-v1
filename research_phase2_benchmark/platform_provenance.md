# Benchmark Platform Provenance Report

**Project:** Fault Resilience Analysis of Post-Quantum Cryptographic Implementations for Space Systems  
**Module:** Phase 2 — Fresh Reproducible Timing Benchmark Platform Provenance  
**Date:** November 10, 2026  
**Auditor / Engineer:** Antigravity AI Engineering Assistant (Pair Programming with Ayush)  

---

## 1. Hardware Architecture

| Parameter | Measured Specification |
|:---|:---|
| **Host Operating System** | `Windows-11-10.0.26300-SP0` |
| **Processor Model** | `11th Gen Intel(R) Core(TM) i7-1165G7 @ 2.80GHz` |
| **Microarchitecture** | Tiger Lake (Intel Core 11th Gen, Willow Cove, 10nm SuperFin) |
| **Instruction Set Architecture** | x86_64 (AMD64, Intel 64) |
| **Hardware Cores / Threads** | 4 Cores / 8 Logical Processors |
| **Total Physical RAM** | 15.79 GB |
| **CPU Base Frequency** | 2.80 GHz (Turbo up to 4.70 GHz) |
| **Timer Source** | `clock_gettime(CLOCK_MONOTONIC)` & Win32 QPC (10 MHz, 100 ns resolution) |

---

## 2. Software Toolchain and Build Provenance

| Component | Provenance / Version |
|:---|:---|
| **C Compiler** | `gcc (Rev3, Built by MSYS2 project) 13.2.0` |
| **Compiler Target** | `x86_64-w64-mingw32` (MinGW-w64 MSYS2 runtime) |
| **Optimization Level** | `-O3` (Standard production release optimization) |
| **Compiler Flags** | `-O3 -Wall -Wextra -Werror -std=c99` |
| **C Standard Compliance** | ISO C99 (`-std=c99`) |
| **Python Environment** | Python 3.12.10 |
| **Git Working Tree** | `Not a git repo (standalone working tree)` |

---

## 3. Discrepancy Reconciliation: Apple M3 Pro / M1 vs. x86_64

In historical repository records and early manuscript drafts, benchmark overhead was reported as `+16.9%` with provenance attributed inconsistently between an Apple M1 (T8103, 8-core ARM64) and Apple M3 Pro (12-core ARM64). No per-iteration timing distributions were archived.

### Key Architectural Differences:
1. **Instruction Set & Register File:**
   - Apple Silicon (ARM64) possesses 31 general-purpose 64-bit registers and high out-of-order execution width (8-wide decode on M1/M3).
   - Intel Tiger Lake (x86_64) possesses 16 general-purpose 64-bit registers with 4-wide decode. Register pressure during NTT butterfly invariant recomputation is slightly higher on x86_64.
2. **Frequency Scaling:**
   - Apple M1/M3 clocks are highly rigid at fixed P-core frequencies (~3.2 GHz for M1, ~4.05 GHz for M3).
   - Intel i7-1165G7 operates with dynamic Intel SpeedStep and Turbo Boost (2.8 GHz to 4.7 GHz), which introduces natural run-to-run variance unless warm-up stabilization and randomized interleaving are applied.
3. **Scientific Policy:**
   - **Never conflate x86_64 results with Apple Silicon numbers.**
   - All results in this directory are strictly labeled as `x86_64-w64-mingw32-gcc-13.2.0`.
