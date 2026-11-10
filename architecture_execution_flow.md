# Architecture Analysis and Execution Flow

**Project:** Fault Resilience Analysis of Post-Quantum Cryptographic Implementations for Space Systems  
**Evaluation Scope:** Complete Software Execution Flow of Monitored ML-KEM-768 Decapsulation  
**Target Architecture:** 7-Stage Radix-2 NTT over $R_q = \mathbb{Z}_q[X]/(X^{256} + 1)$, $q = 3329$  
**Core Components:** `algorithms/source_ref/mlkem/`, `algorithms/source_ref/mlkem_fault_hooks.c`, `tfib_implementation/`

---

## 1. Top-Level Architectural Overview

ML-KEM-768 decapsulation with fault resilience integrates three distinct containment boundaries:
1. **Micro-Level Arithmetic Checking:** Evaluates decoupled algebraic invariants across all 9,856 NTT butterflies without runtime modular division.
2. **Localized Microsecond Rollback:** Catches transient arithmetic upsets, restores pre-butterfly operands from CPU register snapshots, and retries in-place ($K \le 2$).
3. **Outer Fujisaki-Okamoto (FO) Containment:** Provides top-level failsafe protection against evading or unmonitored faults (such as twiddle factor table corruption, memory bitflips, or persistent hardware failure) by deterministically enforcing FIPS 203 Section 7.3 implicit rejection ($K_{\text{rej}} = \text{SHAKE256}(z \parallel c)$).

```mermaid
flowchart TD
    A["crypto_kem_dec(ss, ct, sk)"] --> B["mlk_kem_dec_monitored(ss, ct, sk, &status)"]
    
    subgraph "Phase 1: IND-CPA Decryption (mlk_indcpa_dec)"
        B --> C1["Unpack Ciphertext: u in R_q^3, v in R_q"]
        B --> C2["Unpack Secret Key: s_hat in R_q^3 (Already in NTT form)"]
        B --> C3["Forward Cooley-Tukey NTT on u (3 transforms = 2,688 butterflies)"]
        C3 --> C4["Polynomial Multiplication: s_hat^T * u_hat via mulcache & basemul"]
        C4 --> C5["Inverse Gentleman-Sande NTT on product (1 transform = 896 butterflies)"]
        C5 --> C6["Subtract & Decode: m' = Decode(v - InvNTT(s_hat^T * u_hat))"]
    end

    subgraph "Phase 2: Fujisaki-Okamoto Re-encryption (mlk_indcpa_enc)"
        C6 --> D1["Hash Message: (K_bar', r') = G(m' || H(c))"]
        D1 --> D2["Forward Cooley-Tukey NTT on seed r (3 transforms = 2,688 butterflies)"]
        D2 --> D3["Matrix-Vector Product: A_hat^T * r_hat + errors"]
        D3 --> D4["Inverse Gentleman-Sande NTT on candidate u' (3 transforms = 2,688 butterflies)"]
        D3 --> D5["Inverse Gentleman-Sande NTT on candidate v' (1 transform = 896 butterflies)"]
        D4 & D5 --> D6["Pack Candidate Ciphertext c'"]
    end

    subgraph "Phase 3: Dual-Rail Verification & Fail-Stop Selection"
        D6 --> E1["Primary Check: fail = mlk_ct_memcmp(ct, c')"]
        E1 --> E2["Dual-Rail Reverse Check: fail_chk = XOR accumulator across ct vs c'"]
        E2 --> E3{"Persistent Counter > 0\nor fail != fail_chk\nor fail != 0?"}
        E3 -- "Yes (Fault or Mismatch)" --> E4["Force fail = 0xFF\nCompute K_rej = SHAKE256(z || c)"]
        E3 -- "No (Nominal Clean)" --> E5["Derive Authentic K_valid = H(K_bar' || H(c))"]
        E4 & E5 --> E6["Constant-Time Select: mlk_ct_cmov_zero(ss, kr, 32, fail)"]
    end
```

---

## 2. Detailed Subsystem Execution Flows

### 2.1 ML-KEM-768 Decapsulation Flow

- **Primary Entry Points:**
  - `crypto_kem_dec` in [`algorithms/source_ref/mlkem/src/kem.c:533-539`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/algorithms/source_ref/mlkem/src/kem.c#L533-L539)
  - `mlk_kem_dec_monitored` in [`algorithms/source_ref/mlkem/src/kem.c:387-530`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/algorithms/source_ref/mlkem/src/kem.c#L387-L530)
- **Execution Steps:**
  1. **Hash Ciphertext:** Computes $H(c) = \text{SHA3-256}(c)$ into local buffer.
  2. **IND-CPA Decryption:** Calls `mlk_indcpa_dec(buf, ct, sk)` to recover candidate 32-byte message $m'$:
     - `mlk_unpack_ciphertext(b, v, c)` extracts vector $\mathbf{u} \in R_q^3$ and polynomial $v \in R_q$.
     - `mlk_unpack_sk(skpv, sk)` extracts secret key vector $\hat{\mathbf{s}} \in R_q^3$. **Important:** The secret key is stored pre-transformed in NTT form; it undergoes zero transforms.
     - Vector $\mathbf{u}$ is transformed into frequency domain via `mlk_polyvec_ntt(b)` (3 Forward transforms).
     - Inner product $\hat{\mathbf{s}}^T \cdot \hat{\mathbf{u}}$ is computed via `mlk_polyvec_mulcache_compute` and `mlk_polyvec_basemul_acc_montgomery_cached`.
     - Product polynomial is transformed back to time domain via `mlk_poly_invntt_tomont(sb)` (1 Inverse transform).
     - Polynomial subtraction $v - \hat{\mathbf{s}}^T \hat{\mathbf{u}}$ and message decoding via `mlk_poly_tomsg(buf, v)`.
  3. **Multi-Target Seed Expansion:** Expands candidate message $m'$ concatenated with public key hash: $(\bar{K}', r') = \text{SHA3-512}(m' \parallel H(\text{pk}))$.
  4. **IND-CPA Re-encryption:** Calls `mlk_indcpa_enc(tmp, buf, pk, kr + MLKEM_SYMBYTES)` using coins $r'$:
     - Generates error vectors $\mathbf{e}_1, e_2$ and sample vector $\mathbf{r}$.
     - Transforms ephemeral seed $\mathbf{r}$ via `mlk_polyvec_ntt(sp)` (3 Forward transforms).
     - Multiplies by public matrix $\hat{\mathbf{A}}^T$ and public key vector $\hat{\mathbf{t}}$.
     - Transforms candidate vector $\mathbf{u}'$ via `mlk_polyvec_invntt_tomont(b)` (3 Inverse transforms) and candidate scalar $v'$ via `mlk_poly_invntt_tomont(v)` (1 Inverse transform).
     - Serializes candidate ciphertext $c' = (\mathbf{u}', v')$.
  5. **Verification & Implicit Rejection:** Compares candidate $c'$ with received $c$, queries persistent fault monitors, and emits $K_{\text{valid}}$ or $K_{\text{rej}}$ via constant-time multiplexing.

---

### 2.2 Forward Number Theoretic Transform (Forward NTT)

- **Source Code Locations:**
  - `mlk_poly_ntt` & `mlk_poly_ntt_c` in [`algorithms/source_ref/mlkem/src/poly.c:475-530`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/algorithms/source_ref/mlkem/src/poly.c#L475-L530)
  - `mlk_ntt_layer` in [`algorithms/source_ref/mlkem/src/poly.c:438-461`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/algorithms/source_ref/mlkem/src/poly.c#L438-L461)
  - `mlk_ntt_butterfly_block` in [`algorithms/source_ref/mlkem/src/poly.c:369-428`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/algorithms/source_ref/mlkem/src/poly.c#L369-L428)
- **Algorithm & Invariant:**
  - Forward NTT evaluates 7 layers ($1 \le \text{layer} \le 7$) of Cooley-Tukey (CT) butterflies.
  - In each layer, $128$ butterflies are executed: $7 \times 128 = 896$ butterflies per polynomial.
  - Cooley-Tukey arithmetic equations:
    $$t = \text{fqmul}(v, \zeta) \equiv v \cdot \zeta \cdot R^{-1} \pmod q$$
    $$r_0 = u + t \pmod q, \quad r_1 = u - t \pmod q$$
  - **Cooley-Tukey Invariant Check:**
    Summing the two outputs:
    $$r_0 + r_1 \equiv (u + t) + (u - t) \equiv 2u \pmod q$$
    Difference check (eliminating multiplier cancellation):
    $$r_0 - r_1 \equiv (u + t) - (u - t) \equiv 2t \equiv 2(v \cdot \zeta) \pmod q$$

---

### 2.3 Inverse Number Theoretic Transform (Inverse NTT)

- **Source Code Locations:**
  - `mlk_poly_invntt_tomont` & `mlk_invntt_layer` in [`algorithms/source_ref/mlkem/src/poly.c:537-605`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/algorithms/source_ref/mlkem/src/poly.c#L537-L605)
- **Algorithm & Invariant:**
  - Inverse NTT evaluates 7 layers ($1 \le \text{layer} \le 7$) of Gentleman-Sande (GS) butterflies.
  - Gentleman-Sande arithmetic equations:
    $$r_0 = \text{barrett\_reduce}(u + v) \pmod q$$
    $$d = v - u \pmod q, \quad r_1 = \text{fqmul}(d, \zeta) \pmod q$$
  - **Decoupled Gentleman-Sande Check:**
    To avoid runtime modular division ($\zeta^{-1} \pmod q$), the check is split into two forward verification rails:
    $$\Delta_{\text{sum}} = (r_0 - (u_{\text{saved}} + v_{\text{saved}})) \pmod q \equiv 0$$
    $$\Delta_{\text{mul}} = (r_1 - ((v_{\text{saved}} - u_{\text{saved}}) \cdot \zeta)) \pmod q \equiv 0$$

---

### 2.4 Continuous Invariant Monitoring

- **Source Code Locations:**
  - `native_ntt_monitor_butterfly` in [`algorithms/source_ref/mlkem_fault_hooks.c:600-664`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/algorithms/source_ref/mlkem_fault_hooks.c#L600-L664)
  - `native_invntt_monitor_butterfly` in [`algorithms/source_ref/mlkem_fault_hooks.c:804-874`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/algorithms/source_ref/mlkem_fault_hooks.c#L804-L874)
- **Execution Steps:**
  1. Increments `executed_count`.
  2. Evaluates the decoupled arithmetic checks using snapshot inputs $u_{\text{saved}}, v_{\text{saved}}$ and the operational twiddle $\zeta$.
  3. If $\Delta_{\text{diff}} \neq 0$ or $\Delta_{\text{sum}} \neq 0$:
     - Flags detection, logs `mismatch_count`, and stores `last_failed_layer` and `last_failed_butterfly`.
     - Invokes localized rollback if retry is permitted.

---

### 2.5 Strategy 1: TFIB-REF (Independent Reference Binding)

- **Source Code Locations:**
  - `tfib_ref_monitor_ntt_butterfly` in [`tfib_implementation/tfib_ref.c:33-124`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/tfib_implementation/tfib_ref.c#L33-L124)
  - `tfib_ref_monitor_invntt_butterfly` in [`tfib_implementation/tfib_ref.c:127-206`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/tfib_implementation/tfib_ref.c#L127-L206)
- **Execution Mechanism:**
  - Maintains an independent reference twiddle constant table: `tfib_zetas_ref[128]` located in a separate memory symbol.
  - Lookups expected reference twiddle $\zeta_{\text{ref}} = \text{tfib\_zetas\_ref}[k]$.
  - **Two-Tier Verification:**
    1. Direct Twiddle Comparison: `zeta_op == zeta_ref`.
    2. Independent Arithmetic Check: computes $t_{\text{check}} = \text{fqmul}(v_{\text{saved}}, \zeta_{\text{ref}})$ and verifies output delta.
  - **Autonomous Restoration:** If $\zeta_{\text{op}}$ was corrupted but $\zeta_{\text{ref}}$ is intact, the monitor restores $u_{\text{saved}}, v_{\text{saved}}$ and recomputes the butterfly using $\zeta_{\text{ref}}$, achieving autonomous recovery from twiddle SEUs!

---

### 2.6 Strategy 2: TFIB-META (Metadata Tag Binding)

- **Source Code Locations:**
  - `tfib_meta_monitor_ntt_butterfly` in [`tfib_implementation/tfib_meta.c:36-104`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/tfib_implementation/tfib_meta.c#L36-L104)
  - `tfib_meta_monitor_invntt_butterfly` in [`tfib_implementation/tfib_meta.c:107-171`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/tfib_implementation/tfib_meta.c#L107-L171)
- **Execution Mechanism:**
  - Does not store a full duplicate reference table; instead stores 16-bit precomputed algebraic integrity tags `tfib_zetas_tag[128]`.
  - Computes lightweight tag on operational twiddle:
    $$\text{tag}_{\text{computed}} = ((\zeta_{\text{op}} \times 31337) \oplus (k \times 1337) \oplus \text{0xA55A}) \pmod{2^{16}}$$
  - Compares $\text{tag}_{\text{computed}} == \text{tag}_{\text{expected}}$.
  - Detects twiddle table corruption with minimal memory overhead ($256\text{ B}$ tag array vs $256\text{ B}$ reference table + zero ALU re-multiplication).
  - Because no golden twiddle value is present in TFIB-META, twiddle corruption cannot be repaired locally $\to$ escalates immediately to safe fail-stop.

---

### 2.7 Localized Single-Butterfly Rollback and Retry

- **Source Code Locations:**
  - `native_ntt_monitor_butterfly` in [`mlkem_fault_hooks.c:631-663`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/algorithms/source_ref/mlkem_fault_hooks.c#L631-L663)
  - `native_invntt_monitor_butterfly` in [`mlkem_fault_hooks.c:834-873`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/algorithms/source_ref/mlkem_fault_hooks.c#L834-L873)
- **Rollback Sequence:**
  1. At butterfly entry, input operands are latched in CPU register variables: `u_saved = r[j]; v_saved = r[j+len];`.
  2. The nominal butterfly computes outputs into `r[j]` and `r[j+len]`.
  3. The monitor evaluates $\Delta_{\text{diff}}$ and $\Delta_{\text{sum}}$.
  4. Upon discrepancy:
     - The output pointers are re-assigned from register snapshots: `*r_j = u_saved; *r_j_len = v_saved;`.
     - In-place recomputation is executed using freshly evaluated Montgomery multiplication.
     - Repaired outputs are re-verified.
     - If clean and transient, increments `recovered_count` and commits outputs to polynomial memory.

---

### 2.8 Persistent Fail-Stop Escalation

- **Source Code Locations:**
  - `mlkem_fault_hooks.c:658, 868` (`persistent_count++`)
  - `kem.c:484-496` (`fail = 0xFF` when `persistent_count > 0`)
- **Escalation Logic:**
  - If a fault re-manifests on retry (e.g. permanent stuck-at fault or recurring bitmask), retry fails.
  - The monitor increments `g_ntt_native_monitor.persistent_count++`.
  - Top-level `mlk_kem_dec_monitored` queries `ntt_native_monitor_get_persistent_count()`.
  - If count $> 0$, the decapsulation failure flag is unconditionally forced to `fail = 0xFF`.
  - Constant-time multiplexer `mlk_ct_cmov_zero(ss, kr, 32, fail)` quenches authentic key $K_{\text{valid}}$ and returns deterministic implicit rejection key $K_{\text{rej}}$.

---

### 2.9 Fujisaki–Okamoto Implicit Rejection

- **Source Code Locations:**
  - `mlk_ct_memcmp` & dual-rail verification in [`kem.c:466-510`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/algorithms/source_ref/mlkem/src/kem.c#L466-L510)
  - `mlk_hash_j` in [`kem.c:513-516`](file:///c:/Users/ayush/OneDrive/Documents/Desktop/pqc-research-astra-sec/algorithms/source_ref/mlkem/src/kem.c#L513-L516)
- **Specification Conformance:**
  - Implements FIPS 203 Section 7.3:
    $$K_{\text{rej}} = \text{SHAKE256}(z \parallel c, 32)$$
    where $z = \text{sk}[2368..2399]$ is the 32-byte pseudo-random rejection seed embedded in the private key, and $c$ is the received 1,088-byte ciphertext.
  - **Dual-Rail Verification:** Compares received $c$ and re-encrypted $c'$ in forward order via `mlk_ct_memcmp` and reverse order via `fail_chk` loop:
    ```c
    uint8_t fail_chk = 0;
    for (size_t i = 0; i < MLKEM_INDCCA_CIPHERTEXTBYTES; i++) {
        fail_chk |= (ct[MLKEM_INDCCA_CIPHERTEXTBYTES - 1 - i] ^ tmp[MLKEM_INDCCA_CIPHERTEXTBYTES - 1 - i]);
    }
    fail_chk = mlk_ct_cmask_nonzero_u8(fail_chk);
    if (fail != fail_chk) fail = 0xFF;
    ```
  - Prevents fault-injection attacks targeting the comparison predicate register (`fail = 0`).

---

## 3. Comprehensive Transform and Butterfly Inventory

Table 3.1 details the exact execution order, calling function, algorithm, domain transition, and butterfly counts across ML-KEM-768 decapsulation:

### Table 3.1: Complete Decapsulation Transform Inventory

| Sequence | Routine | Calling Site | Target | Ring Dimension | Input $\to$ Output Domain | Algorithm | Butterflies | Monitored? |
|:---:|:---|:---|:---|:---:|:---:|:---:|:---:|:---:|
| 1–3 | `mlk_indcpa_dec` | `indcpa.c:619` | Ciphertext $\mathbf{u} \in R_q^3$ | $k=3$ | Standard $\to$ NTT | Cooley-Tukey | $3 \times 896 = 2{,}688$ | YES (`poly.c:408`) |
| 4 | `mlk_indcpa_dec` | `indcpa.c:622` | Inner Product $\hat{\mathbf{s}}^T \hat{\mathbf{u}}$ | $1$ | NTT $\to$ Standard | Gentleman-Sande | $1 \times 896 = 896$ | YES (`poly.c:589`) |
| 5–7 | `mlk_indcpa_enc` | `indcpa.c:558` | Ephemeral Seed $\mathbf{r} \in R_q^3$ | $k=3$ | Standard $\to$ NTT | Cooley-Tukey | $3 \times 896 = 2{,}688$ | YES (`poly.c:408`) |
| 8–10 | `mlk_indcpa_enc` | `indcpa.c:564` | Candidate $\mathbf{u}' \in R_q^3$ | $k=3$ | NTT $\to$ Standard | Gentleman-Sande | $3 \times 896 = 2{,}688$ | YES (`poly.c:589`) |
| 11 | `mlk_indcpa_enc` | `indcpa.c:565` | Candidate Scalar $v' \in R_q$ | $1$ | NTT $\to$ Standard | Gentleman-Sande | $1 \times 896 = 896$ | YES (`poly.c:589`) |
| **Total** | **All 11 Transforms** | — | — | — | — | **Dual CT/GS** | **9,856** | **100% Coverage** |

