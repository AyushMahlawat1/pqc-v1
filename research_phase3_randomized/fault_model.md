# Formal Fault Model Specification for ML-KEM-768 Transform Monitoring

**Project:** Fault Resilience Analysis of Post-Quantum Cryptographic Implementations for Space Systems  
**Protocol:** ASTRA-Sec: Post-Quantum End-to-End Secure Messaging and Delay-Tolerant Cryptographic Resilience for Space Networks  
**Case Study:** Software-Level Fault Resilience for ML-KEM-768: Dual-Transform NTT Invariant Monitoring, Localized Register Rollback, and Containment  
**Module:** Research Phase 3 — Task 3: Fault Taxonomy & Invariant Violation Model  
**Date:** November 10, 2026  
**Auditor / Engineer:** Antigravity AI Engineering Assistant (Pair Programming with Ayush)  

---

## 1. Physical Motivation and Single-Event Upset (SEU) Modeling

In space environments, ionizing radiation (heavy ions, galactic cosmic rays, solar energetic particles) induces transient bit-flips (Single-Event Upsets, SEUs) and permanent stuck-at faults (Single-Event Functional Interrupts / Single-Event Latchup) in satellite avionics memory, register files, and processor ALUs.

This specification models software-level fault manifestations across the Number Theoretic Transform (NTT) butterfly networks of ML-KEM-768 (FIPS 203) during decapsulation.

---

## 2. NTT Mathematical Background and Invariant Checking

### 2.1 Forward Cooley–Tukey (CT) Butterfly
Given inputs $u, v \in \mathbb{Z}_q$ and twiddle factor $\zeta \in \mathbb{Z}_q$ with Montgomery product $t \equiv v \cdot \zeta \cdot R^{-1} \pmod q$:
$$\begin{aligned}
r_j &\equiv u + t \pmod q \\
r_{j+\text{len}} &\equiv u - t \pmod q
\end{aligned}$$

**Dual Forward Invariants:**
$$\begin{aligned}
\text{Difference Invariant:} & \quad r_j - r_{j+\text{len}} - 2t \equiv 0 \pmod q \\
\text{Sum Invariant:} & \quad r_j + r_{j+\text{len}} - 2u \equiv 0 \pmod q
\end{aligned}$$

### 2.2 Inverse Gentleman–Sande (GS) Butterfly
Given inputs $u, v \in \mathbb{Z}_q$ and twiddle factor $\zeta \in \mathbb{Z}_q$:
$$\begin{aligned}
r_j &\equiv \text{Barrett}(u + v) \pmod q \\
r_{j+\text{len}} &\equiv (v - u) \cdot \zeta \cdot R^{-1} \pmod q
\end{aligned}$$

**Dual Inverse Invariants:**
$$\begin{aligned}
\text{Adder Sum Invariant:} & \quad r_j - (u + v) \equiv 0 \pmod q \\
\text{Multiplier Difference Invariant:} & \quad r_{j+\text{len}} - (v - u)\zeta R^{-1} \equiv 0 \pmod q
\end{aligned}$$

---

## 3. Taxonomy of Fault Suites

The randomized campaign evaluates 7 primary fault suites representing distinct microarchitectural loci:

### Table 3.1: Fault Suites and Injection Semantics

| Suite Identifier | Locus Injected | Perturbation Mechanism | Target Countermeasure | Failure Mode Modeled |
|:---|:---|:---|:---|:---|
| `CLEAN_CONTROL` | None | None (Zero fault) | All | False alarm rate verification |
| `OP_TWIDDLE_TRANSIENT` | Operational Twiddle $\zeta_{\text{op}}$ | $\zeta \leftarrow \zeta \oplus (1 \ll b)$, $b \in [0, 15]$ | All | Single-event upset in twiddle cache/bus |
| `OP_TWIDDLE_PERSISTENT` | Operational Twiddle $\zeta_{\text{op}}$ | $\zeta \leftarrow \zeta \oplus (1 \ll b)$, stuck across retries | All | Stuck-at cell in ROM / SRAM twiddle table |
| `REF_TWIDDLE_TRANSIENT` | Reference Twiddle $\zeta_{\text{ref}}$ | $\zeta_{\text{ref}} \leftarrow \zeta_{\text{ref}} \oplus (1 \ll b)$ | TFIB-REF | SEU in independent reference storage |
| `REF_TWIDDLE_PERSISTENT`| Reference Twiddle $\zeta_{\text{ref}}$ | $\zeta_{\text{ref}} \leftarrow \zeta_{\text{ref}} \oplus (1 \ll b)$, stuck | TFIB-REF | Permanent defect in reference table |
| `META_TAG_TRANSIENT` | Precomputed Metadata Tag | $\text{tag} \leftarrow \text{tag} \oplus (1 \ll b)$ | TFIB-META | SEU in metadata integrity table |
| `META_TAG_PERSISTENT` | Precomputed Metadata Tag | $\text{tag} \leftarrow \text{tag} \oplus (1 \ll b)$, stuck | TFIB-META | Permanent defect in metadata table |
| `SIMULTANEOUS_COMMON_MODE` | Both $\zeta_{\text{op}}$ and $\zeta_{\text{ref}}$ | Identical bit-flip on both tables | BASELINE, TFIB-REF, TFIB-META | Common-mode bus / DMA / source corruption |
| `CHECKER_LOGIC_TRANSIENT`| Comparator Arithmetic | Comparator predicate toggle ($s \oplus 1$) | All | Glitch in ALU comparator during check |
| `CHECKER_LOGIC_PERSISTENT`| Comparator Arithmetic | Persistent comparator stuck-at error | All | Permanent ALU defect in comparator |

---

## 4. Countermeasure Recovery Semantics

### 4.1 Localized Rollback ($K \le 2$)
Upon detecting an invariant violation:
1. Input operands $(u_{\text{saved}}, v_{\text{saved}})$ are restored from stack register snapshots.
2. In **TFIB-REF**: If $\zeta_{\text{op}}$ was corrupted, the butterfly recomputes using $\zeta_{\text{ref}}[k]$.
3. In **TFIB-META**: Recomputes butterfly using $\zeta_{\text{op}}$. If $\zeta_{\text{op}}$ was corrupted, metadata cannot reconstruct the valid twiddle, escalating to fail-stop.
4. Retry limit is bounded: $K = 2$. If invariant fails after retry, system escalates to fail-stop.

### 4.2 Fail-Stop Containment
When recovery is exhausted or impossible:
- Decapsulation returns `MLK_DECAPS_STATUS_FAULT` (`0x5A5A5A5B`).
- Output buffer is assigned the Fujisaki–Okamoto rejection key $K_{\text{rej}} = \text{SHAKE256}(z \parallel c)$.
- The corrupted plaintext candidate is completely purged from stack and registers.

---
*Document certified for Phase 3 randomized fault injection campaign.*

