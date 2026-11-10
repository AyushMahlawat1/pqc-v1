# Architecture Trace: NTT Monitoring and Fault Instrumentation in ML-KEM-768

**Research Project:** Fault Resilience Analysis of Post-Quantum Cryptographic Implementations for Space Systems  
**Protocol:** ASTRA-Sec: Post-Quantum End-to-End Secure Messaging and Delay-Tolerant Cryptographic Resilience for Space Networks  
**Case Study:** Software-Level Fault Resilience for ML-KEM-768: Dual-Transform NTT Invariant Monitoring, Localized Register Rollback, and Containment  
**Document:** Phase 1 Coverage — Architecture Trace  
**Generated:** 2026-11-10

---

## Table of Contents

1. [NTT Entry Points](#1-ntt-entry-points)
2. [Forward NTT Call Chain](#2-forward-ntt-call-chain)
3. [Inverse NTT Call Chain](#3-inverse-ntt-call-chain)
4. [Butterfly Computation Locations](#4-butterfly-computation-locations)
5. [Monitoring Hook Locations](#5-monitoring-hook-locations)
6. [TFIB-REF Integration](#6-tfib-ref-integration)
7. [TFIB-META Integration](#7-tfib-meta-integration)
8. [Fault-Injection Entry Points](#8-fault-injection-entry-points)
9. [The 9,856 Figure Explained](#9-the-9856-figure-explained)
10. [Existing Instrumentation Limitations](#10-existing-instrumentation-limitations)

---

## 1. NTT Entry Points

The NTT transform in this codebase operates on two data types: individual polynomials (`poly`) and polynomial vectors (`polyvec`). Each has a forward and inverse variant. The table below maps the public-facing entry points to their internal C implementations.

| Entry Point | Direction | Operand | Source Location |
|---|---|---|---|
| `mlk_poly_ntt` | Forward | Single `poly` (256 int16_t coefficients) | `poly.c` |
| `mlk_poly_invntt_tomont` | Inverse | Single `poly` | `poly.c` |
| `mlk_polyvec_ntt` | Forward | `polyvec` (k=3 polynomials for ML-KEM-768) | `polyvec.c` |
| `mlk_polyvec_invntt_tomont` | Inverse | `polyvec` (k=3 polynomials) | `polyvec.c` |

The `polyvec` variants are simple loops over `k` polynomials, delegating each element to the scalar `mlk_poly_ntt` or `mlk_poly_invntt_tomont` respectively. Consequently, **all butterfly-level logic ultimately resides in the scalar polynomial transforms**.

For ML-KEM-768, `k = 3`, meaning each `polyvec` call issues exactly **3 scalar NTT calls**, producing `3 × 896 = 2,688` butterfly operations.

> [!NOTE]
> The function `mlk_poly_ntt_c` is the portable C reference implementation of the forward NTT, located at `algorithms/source_ref/mlkem/src/poly.c:475-507`. Platform-optimized assembly variants may exist but do not carry the research hooks; all monitored execution paths route through this C implementation when `MLKEM_RESEARCH_FAULT_HOOKS` is defined.

---

## 2. Forward NTT Call Chain

### Call Chain Overview

```
mlk_poly_ntt(poly *r)
  └─► mlk_poly_ntt_c(poly *r)                        [poly.c:475-507]
        └─► for layer = 1 to 7:
              mlk_ntt_layer(r, layer)
                └─► for start = 0, step = 2*len, len = N/2^layer:
                      mlk_ntt_butterfly_block(r, zeta, start, len, layer)
                        └─► for j = start to start+len-1:
                              [CT butterfly: r[j], r[j+len]]
                              [4 research hooks if MLKEM_RESEARCH_FAULT_HOOKS]
```

### Layer Parameters

| Layer | `len` = N/2^layer | Butterfly groups | Butterflies/group | Total butterflies |
|---|---|---|---|---|
| 1 | 128 | 1 | 128 | 128 |
| 2 | 64 | 2 | 64 | 128 |
| 3 | 32 | 4 | 32 | 128 |
| 4 | 16 | 8 | 16 | 128 |
| 5 | 8 | 16 | 8 | 128 |
| 6 | 4 | 32 | 4 | 128 |
| 7 | 2 | 64 | 2 | 128 |
| **Total** | | | | **896** |

Each layer contributes exactly 128 butterflies regardless of `len`, because as `len` halves, the number of butterfly groups doubles.

### Butterfly Index Formula

Within `mlk_ntt_butterfly_block`, each individual butterfly at inner-loop index `j` is assigned a canonical index:

```
b_idx = (start / (2 * len)) * len + (j - start)
```

This maps every butterfly to a unique `(layer, b_idx)` pair, where `b_idx ∈ [0, 127]` for all layers. The pair `(layer, b_idx)` serves as the primary key for TFIB twiddle-factor lookup.

### Forward NTT Mermaid Flowchart

```mermaid
flowchart TD
    A["mlk_poly_ntt(poly *r)"] --> B["mlk_poly_ntt_c(poly *r)\npoly.c:475-507"]
    B --> C{"for layer = 1..7"}
    C --> D["mlk_ntt_layer(r, layer)\nCompute len = N >> layer\nSelect zeta for this layer"]
    D --> E{"for start = 0;\nstart < N;\nstart += 2*len"}
    E --> F["mlk_ntt_butterfly_block(r, zeta, start, len, layer)\npoly.c:390-426"]
    F --> G{"for j = start;\nj < start+len;\nj++"}
    G --> H["Compute b_idx\nb_idx = (start/(2*len))*len + (j-start)"]
    H --> I["hook_mid_ntt_pre_butterfly\n(layer, b_idx, &zeta_val,\n &r[j], &r[j+len], j, j+len)"]
    I --> J["t = fqmul(r[j+len], zeta)\nMontgomery multiplication"]
    J --> K["hook_mid_ntt_post_mul\n(layer, b_idx, &t, j, j+len)"]
    K --> L["CT butterfly:\nr[j+len] = r[j] - t\nr[j]     = r[j] + t"]
    L --> M["hook_mid_ntt_butterfly\n(layer, b_idx, zeta_val,\n &r[j], &r[j+len], t, j, j+len)"]
    M --> N["native_ntt_monitor_butterfly\n(layer, b_idx, zeta_val,\n u_saved, v_saved, t,\n &r[j], &r[j+len])"]
    N --> O{"more j?"}
    O -- yes --> G
    O -- no --> P{"more start groups?"}
    P -- yes --> E
    P -- no --> Q["hook_mid_ntt_layer_end\n(layer, r)\nCalled once per layer"]
    Q --> R{"more layers?"}
    R -- yes --> C
    R -- no --> S["Return — poly r is\nnow in NTT domain"]
```

---

## 3. Inverse NTT Call Chain

### Call Chain Overview

```
mlk_poly_invntt_tomont(poly *r)
  └─► mlk_poly_invntt_tomont_c(poly *r)              [poly.c:537-619]
        └─► for layer = 7 downto 1:
              mlk_invntt_layer(r, layer)              [poly.c:537-619]
                └─► for start = 0, step = 2*len, len = N/2^layer:
                      [GS butterfly block]
                        └─► for j = start to start+len-1:
                              [GS butterfly: r[j], r[j+len]]
                              [4 research hooks if MLKEM_RESEARCH_FAULT_HOOKS]
```

### Key Differences from Forward NTT

| Property | Forward NTT | Inverse NTT |
|---|---|---|
| Layer traversal | 1 → 7 (ascending) | 7 → 1 (descending) |
| Butterfly type | Cooley-Tukey (CT) | Gentleman-Sande (GS) |
| Zeta usage | multiply, then add/subtract | subtract first, then multiply |
| Post-processing | none | multiply all coefficients by `f = 3303` (Montgomery form of `n^{-1}`) |
| Total butterflies | 896 per polynomial | 896 per polynomial |

The butterfly index formula `b_idx = (start / (2 * len)) * len + (j - start)` is **identical** in both directions, enabling the same TFIB twiddle-factor lookup table to be used for verification in both directions (with appropriate zeta sign conventions).

---

## 4. Butterfly Computation Locations

### Forward NTT Butterfly — `mlk_ntt_butterfly_block` (poly.c:390–426)

The Cooley-Tukey (CT) butterfly computes:

```
t        = fqmul(r[j + len], zeta)   // Montgomery multiply
r[j+len] = r[j] - t                  // subtract
r[j]     = r[j] + t                  // add
```

Where `fqmul` performs modular multiplication in Montgomery form with modulus `q = 3329`.

**Hook insertion points (active only when `MLKEM_RESEARCH_FAULT_HOOKS` is defined):**

```c
// 1. Before fqmul — capture pre-butterfly state
hook_mid_ntt_pre_butterfly(layer, b_idx, &zeta_val, &r[j], &r[j+len], j, j+len);

t = fqmul(r[j + len], zeta_val);

// 2. After fqmul — capture intermediate product t
hook_mid_ntt_post_mul(layer, b_idx, &t, j, j+len);

r[j + len] = r[j] - t;
r[j]       = r[j] + t;

// 3. After full butterfly — capture output
hook_mid_ntt_butterfly(layer, b_idx, zeta_val, &r[j], &r[j+len], t, j, j+len);

// 4. Invariant monitor + rollback (the TFIB dispatch point)
native_ntt_monitor_butterfly(layer, b_idx, zeta_val, u_saved, v_saved, t, &r[j], &r[j+len]);
```

### Inverse NTT Butterfly — `mlk_invntt_layer` (poly.c:565–600)

The Gentleman-Sande (GS) butterfly computes:

```
diff     = r[j] - r[j + len]         // difference
r[j]     = r[j] + r[j + len]         // sum (Montgomery addition)
r[j+len] = fqmul(diff, zeta)         // multiply difference by twiddle
```

**Hook insertion points (active only when `MLKEM_RESEARCH_FAULT_HOOKS` is defined):**

```c
// 1. Before butterfly — capture pre-butterfly state
hook_mid_invntt_pre_butterfly(layer, b_idx, &zeta_val, &r[j], &r[j+len], j, j+len);

diff       = r[j] - r[j + len];

// 2. After difference computation
hook_mid_invntt_post_diff(layer, b_idx, &diff, j, j+len);

r[j]       = r[j] + r[j + len];
r[j + len] = fqmul(diff, zeta_val);

// 3. After full butterfly — capture output
hook_mid_invntt_butterfly(layer, b_idx, zeta_val, &r[j], &r[j+len], j, j+len);

// 4. Invariant monitor + rollback (the TFIB dispatch point)
native_invntt_monitor_butterfly(layer, b_idx, zeta_val, u_saved, v_saved, &r[j], &r[j+len]);
```

> [!IMPORTANT]
> The `u_saved` and `v_saved` values are captured **before** the butterfly executes, enabling rollback to the pre-butterfly state if the monitor detects a fault. The rollback budget is `K ≤ 2`; on second persistent failure the system escalates to fail-stop suppression.

---

## 5. Monitoring Hook Locations

### Hook Summary Table

| Hook | Direction | Timing | Arguments | Purpose |
|---|---|---|---|---|
| `hook_mid_ntt_pre_butterfly` | Forward | Before `fqmul` | `layer, b_idx, &zeta, &r[j], &r[j+len], j, j+len` | Capture/modify pre-state; fault injection point |
| `hook_mid_ntt_post_mul` | Forward | After `fqmul`, before butterfly | `layer, b_idx, &t, j, j+len` | Capture/modify intermediate product |
| `hook_mid_ntt_butterfly` | Forward | After full butterfly | `layer, b_idx, zeta, &r[j], &r[j+len], t, j, j+len` | Capture post-state |
| `native_ntt_monitor_butterfly` | Forward | After full butterfly | `layer, b_idx, zeta, u_saved, v_saved, t, &r[j], &r[j+len]` | **Primary TFIB dispatch: invariant check + rollback** |
| `hook_mid_ntt_layer_end` | Forward | After all butterflies in a layer | `layer, r` | Layer-granularity observation; called once per layer |
| `hook_mid_invntt_pre_butterfly` | Inverse | Before GS difference | `layer, b_idx, &zeta, &r[j], &r[j+len], j, j+len` | Capture/modify pre-state; fault injection point |
| `hook_mid_invntt_post_diff` | Inverse | After difference, before sum/mul | `layer, b_idx, &diff, j, j+len` | Capture/modify intermediate difference |
| `hook_mid_invntt_butterfly` | Inverse | After full GS butterfly | `layer, b_idx, zeta, &r[j], &r[j+len], j, j+len` | Capture post-state |
| `native_invntt_monitor_butterfly` | Inverse | After full GS butterfly | `layer, b_idx, zeta, u_saved, v_saved, &r[j], &r[j+len]` | **Primary TFIB dispatch: invariant check + rollback** |

The hooks `hook_mid_ntt_*` and `hook_mid_invntt_*` are weak-linked no-ops unless overridden by a research harness. `native_ntt_monitor_butterfly` and `native_invntt_monitor_butterfly` (defined in `mlkem_fault_hooks.c`) contain the actual TFIB dispatch logic and are non-optional when hooks are compiled in.

---

## 6. TFIB-REF Integration

### Source: `tfib_implementation/tfib_ref.c`

TFIB-REF (Transform Fault Invariant Baseline — Reference) verifies each butterfly against arithmetically recomputed reference values derived from the canonical ML-KEM-768 twiddle-factor table.

### Forward NTT Monitor: `tfib_ref_monitor_ntt_butterfly`

**Signature:**
```c
void tfib_ref_monitor_ntt_butterfly(
    int layer, int b_idx,
    int16_t zeta_op,
    int16_t u_saved, int16_t v_saved,
    int16_t t_used,
    int16_t *r_j, int16_t *r_j_len
);
```

**Execution flow:**

```
1. g_tfib_ref_stats.executed_count++

2. k = tfib_twiddle_idx_ntt(layer, b_idx)
   → deterministic index into tfib_zetas_ref[]

3. expected_zeta = tfib_zetas_ref[k]

4. Check invariants:
   - twiddle_mismatch  : (zeta_op != expected_zeta)
   - diff_c            : (*r_j - *r_j_len) must equal 2 * t_used (CT sum/diff identity)
   - sum_c             : (*r_j + *r_j_len) must equal 2 * u_saved (conservation identity)

5. If (twiddle_mismatch || diff_c != 0 || sum_c != 0):
   a. Rollback: *r_j = u_saved; *r_j_len = v_saved
   b. Retry butterfly with reference zeta
   c. g_tfib_ref_stats.mismatch_count++
   d. g_tfib_ref_stats.retry_attempt_count++
   e. Re-verify after retry:
      - Success: g_tfib_ref_stats.recovered_count++
      - Failure: g_tfib_ref_stats.persistent_fail_count++
                 → Escalate to fail-stop suppression
```

### Inverse NTT Monitor: `tfib_ref_monitor_invntt_butterfly`

Analogous to the forward monitor with the following differences:
- Uses GS butterfly arithmetic identities for `diff_c` / `sum_c` checks.
- Zeta lookup uses the same `tfib_twiddle_idx_ntt(layer, b_idx)` function (twiddle table is direction-agnostic at the index level; sign conventions are embedded in the reference values).

### TFIB-REF Invariant: The CT Butterfly Identity

For a Cooley-Tukey butterfly with inputs `u_saved`, `v_saved` and twiddle `ζ`:

$$t = \zeta \cdot v_{\text{saved}} \pmod{q}$$
$$r[j] = u_{\text{saved}} + t, \quad r[j+\text{len}] = u_{\text{saved}} - t$$

The monitor checks that the **post-butterfly values** satisfy:

$$r[j] + r[j+\text{len}] = 2 \cdot u_{\text{saved}} \pmod{q}$$
$$r[j] - r[j+\text{len}] = 2 \cdot t \pmod{q}$$

Any deviation signals a transient fault in the butterfly execution.

> [!IMPORTANT]
> TFIB-REF is **blind to simultaneous common-mode faults** (SIMULTANEOUS_COMMON_MODE), i.e., faults that corrupt both `r[j]` and `r[j+len]` by the same additive bias. Such faults can satisfy the sum/difference invariants while still carrying corrupted data. This is by design — TFIB-REF trades fault-model completeness for arithmetic simplicity. TFIB-META addresses this limitation.

---

## 7. TFIB-META Integration

### Source: `tfib_implementation/tfib_meta.c`

TFIB-META (Transform Fault Invariant Baseline — Metadata) augments the arithmetic invariant checks with a precomputed **16-bit tag** per twiddle factor. The tag binds the twiddle factor identity to its structural position `(layer, b_idx)`, enabling detection of faults that corrupt the zeta value itself without corrupting the arithmetic residuals.

### Forward NTT Monitor: `tfib_meta_monitor_ntt_butterfly`

**Signature:**
```c
void tfib_meta_monitor_ntt_butterfly(
    int layer, int b_idx,
    int16_t zeta_op,
    int16_t u_saved, int16_t v_saved,
    int16_t t_used,
    int16_t *r_j, int16_t *r_j_len
);
```

**Execution flow:**

```
1. k = tfib_twiddle_idx_ntt(layer, b_idx)

2. expected_tag = tfib_zetas_tag[k]          // 16-bit precomputed tag
   computed_tag = tfib_meta_compute_tag(zeta_op, k)

3. tag_mismatch = (computed_tag != expected_tag)

4. Also check arithmetic invariants (same diff_c / sum_c as REF)

5. If (tag_mismatch || diff_c != 0 || sum_c != 0):
   a. Rollback: *r_j = u_saved; *r_j_len = v_saved
   b. If tag_mismatch (zeta corrupted):
      → Cannot safely repair — escalate to fail-stop immediately
   c. Else (arithmetic fault only, zeta trusted):
      → Retry butterfly with trusted zeta from tfib_zetas_ref[k]
      → Increment retry/recovered/persistent_fail counters
```

### TFIB-META vs TFIB-REF: Key Comparison

| Property | TFIB-REF | TFIB-META |
|---|---|---|
| Twiddle verification | Arithmetic recompute | 16-bit tag comparison |
| Detects corrupted zeta | Partially (via diff_c mismatch) | Directly (tag mismatch) |
| Detects simultaneous common-mode | No | Partially (via tag) |
| Can repair corrupted zeta | Yes (uses `tfib_zetas_ref[k]`) | No (safe fail-stop) |
| Memory overhead | Reference zeta table only | Reference + tag tables |
| Latency | Higher (recompute) | Lower (tag lookup) |

### Inverse NTT Monitor: `tfib_meta_monitor_invntt_butterfly`

Analogous to the forward variant, using GS butterfly arithmetic identities for invariant checking. Tag lookup is identical (`tfib_zetas_tag[k]`).

---

## 8. Fault-Injection Entry Points

The fault injection framework intersects the hook layer in two ways: through global fault configuration structures and through hook interception.

### Global Fault Configuration Structures

| Structure | File | Purpose |
|---|---|---|
| `g_mlkem_fault` | `mlkem_fault_hooks.c` | Specifies which butterfly `(layer, b_idx)` to corrupt, the fault model (bit-flip, additive, zero), and the target register (zeta, u, v, t) |
| `g_tfib_fault` | `tfib_core.c` / `tfib_fault.c` | Fault injection targeting TFIB-internal state: tag tables, zeta tables, stats counters |

### Fault Model Entry via `hook_mid_ntt_pre_butterfly`

The primary fault injection point is `hook_mid_ntt_pre_butterfly`, called **before** `fqmul`. When a research harness overrides this hook:

```
hook_mid_ntt_pre_butterfly(layer, b_idx, &zeta_val, &r[j], &r[j+len], j, j+len)
  │
  ├─ Check g_mlkem_fault.target_layer == layer
  ├─ Check g_mlkem_fault.target_b_idx == b_idx
  └─ Apply fault model to: *zeta_val, *r[j], or *r[j+len]
       ├─ BIT_FLIP:   target ^= (1 << bit_position)
       ├─ ADDITIVE:   target += delta
       └─ ZERO:       target = 0
```

This design means faults are injected **at butterfly granularity**, matching the monitoring resolution of the TFIB subsystem.

### Secondary Fault Entry via `hook_mid_ntt_post_mul`

The hook `hook_mid_ntt_post_mul` allows corruption of the intermediate product `t` **after** the twiddle multiplication but **before** the CT add/subtract. This models faults in the multiply-accumulate unit that affect only the intermediate register, not the input state.

### TFIB Mode Selection (not a fault point, but a control path)

```
tfib_set_mode(TFIB_MODE_BASELINE | TFIB_MODE_REF | TFIB_MODE_META)
  └─► stored in tfib_core state
        └─► native_ntt_monitor_butterfly reads mode and dispatches:
              TFIB_MODE_REF  → tfib_ref_monitor_ntt_butterfly(...)
              TFIB_MODE_META → tfib_meta_monitor_ntt_butterfly(...)
              TFIB_MODE_BASELINE → no-op (count only)
```

---

## 9. The 9,856 Figure Explained

### Overview

The figure **9,856** is the **total butterfly operation count** executed across a complete ML-KEM-768 decapsulation cycle, including the Fujisaki-Okamoto (FO) re-encryption step. It is **not** the count of unique butterfly positions.

### Unique vs. Total Butterfly Count

| Metric | Forward NTT | Inverse NTT |
|---|---|---|
| Unique `(layer, b_idx)` pairs | 7 × 128 = **896** | 7 × 128 = **896** |
| Total executed across all polynomial calls | **5,376** | **4,480** |

The same 896 unique positions are visited **multiple times** across different polynomial operands. The TFIB monitor tracks `(layer, b_idx)` only — it does **not** know which polynomial call it is currently monitoring.

### Per-NTT-Call Butterfly Count Table

| Phase | Operation | Polynomials | Butterflies/poly | Total butterflies |
|---|---|---|---|---|
| **Decapsulation** (`mlk_indcpa_dec`) | `mlk_polyvec_ntt(b)` — Forward NTT on ciphertext u | 3 | 896 | **2,688** |
| **Decapsulation** (`mlk_indcpa_dec`) | `mlk_poly_invntt_tomont(sb)` — Inverse NTT on scalar sb | 1 | 896 | **896** |
| **FO Re-encryption** (`mlk_indcpa_enc_internal`) | `mlk_polyvec_ntt(sp)` — Forward NTT on randomness | 3 | 896 | **2,688** |
| **FO Re-encryption** (`mlk_indcpa_enc_internal`) | `mlk_polyvec_invntt_tomont(b)` — Inverse NTT on b vector | 3 | 896 | **2,688** |
| **FO Re-encryption** (`mlk_indcpa_enc_internal`) | `mlk_poly_invntt_tomont(v)` — Inverse NTT on scalar v | 1 | 896 | **896** |
| | | | **Forward total** | **5,376** |
| | | | **Inverse total** | **4,480** |
| | | | **Grand total** | **9,856** |

### Verification Against `g_ntt_native_monitor.executed_count`

After a clean (fault-free) decapsulation:

```
g_ntt_native_monitor.executed_count (forward) == 5,376
g_ntt_native_monitor.executed_count (inverse) == 4,480
```

If the layer_mask excludes any layers (e.g., `layer_mask = 0x3F` excludes layer 7), the executed_count will be proportionally lower. With `layer_mask = 0x7F` (all 7 layers), the full 9,856 total is observed.

> [!NOTE]
> The 9,856 figure is derived from ML-KEM-768 specifically (`k = 3`). For ML-KEM-512 (`k = 2`) or ML-KEM-1024 (`k = 4`), the polyvec dimensions change and the total butterfly count scales accordingly.

---

## 10. Existing Instrumentation Limitations

The following limitations are present in the current instrumentation architecture. They define the coverage gaps that Phase 1 research must characterize and that future phases must address.

### 10.1 No Per-Polynomial-Call Identity in the Existing Monitor

**Problem:** `native_ntt_monitor_butterfly` receives `(layer, b_idx)` but has **no parameter identifying which polynomial** in a polyvec call is currently being processed.

**Impact:** The monitor cannot distinguish between:
- The first polynomial in `mlk_polyvec_ntt(b)` during decapsulation
- The second polynomial in `mlk_polyvec_ntt(sp)` during FO re-encryption

Both present as `(layer=3, b_idx=47)` (for example) to the monitor. If a fault is injected targeting a specific polynomial operand, the monitor cannot selectively suppress or report it. Fault injection campaigns that need per-polynomial precision must use the hook layer (`hook_mid_ntt_pre_butterfly`) with an external call counter.

### 10.2 No Per-Butterfly Coverage Bitmask — Only Aggregate `executed_count`

**Problem:** The stats structure `g_ntt_native_monitor` tracks:
- `executed_count` — scalar total across all butterflies and polynomial calls
- `mismatch_count`, `retry_attempt_count`, `recovered_count`, `persistent_fail_count`

There is **no per-`(layer, b_idx)` execution bitmask** or histogram.

**Impact:** It is impossible to determine, post-run, which specific `(layer, b_idx)` positions were monitored and how many times each was visited. If a bug causes certain butterfly indices to be skipped, `executed_count` will be lower than expected but the specific missing positions will not be identifiable without additional instrumentation.

**Recommended future addition:** A `uint8_t executed_mask[7][128]` coverage bitmask, or a `uint16_t visit_count[7][128]` histogram.

### 10.3 `layer_mask` Can Exclude Layers, Creating Silent Coverage Gaps

**Problem:** `native_ntt_monitor_butterfly` checks a bitmask:

```c
if (!(g_ntt_native_monitor.layer_mask & (1 << (layer - 1)))) return;
```

If `layer_mask` is not `0x7F` (all 7 layers), some layers pass through the butterfly executor **without any invariant checking**. The current default is `layer_mask = 0x7F`, but experiment configurations can reduce this.

**Impact:** A misconfigured `layer_mask` creates a silent monitoring gap. Faults injected in excluded layers will not be detected, rolled back, or counted. The `executed_count` drop is the only observable signal, and it requires knowing the expected count to interpret.

> [!CAUTION]
> Experiment configurations that set `layer_mask` to anything other than `0x7F` for fault-resilience evaluation are invalid unless explicitly studying layer-selective monitoring. Always verify `executed_count == 9856` (or the expected count for the specific scenario) at the end of every clean decapsulation run.

### 10.4 TFIB-REF is Blind to SIMULTANEOUS_COMMON_MODE Faults (By Design)

**Problem:** A common-mode fault that adds the same bias `δ` to both `r[j]` and `r[j+len]` simultaneously will satisfy:

$$r[j] + r[j+\text{len}] = 2 \cdot u_{\text{saved}} + 2\delta \pmod{q}$$

The sum residual `sum_c` will be `2δ ≠ 0`, **but only if `δ` is not a multiple of `q`**. For faults that corrupt both outputs by exactly `q` or `0`, the invariant passes.

More critically, a fault model that injects the same additive error into both `r[j]` and `r[j+len]` proportionally (preserving their difference) will pass the `diff_c` check while corrupting both values.

**Impact:** This is a known and documented limitation of the dual-transform CT/GS invariant structure. TFIB-REF cannot detect simultaneous common-mode corruption without additional structural redundancy (e.g., a checksum over the full polynomial after each layer). TFIB-META partially mitigates this via tag-based zeta verification but does not fully close the gap.

**Fault models in scope for TFIB-REF:** Single-register transient faults (SEU-class), twiddle corruption (single), arithmetic unit glitches producing incorrect `t`. **Out of scope:** SIMULTANEOUS_COMMON_MODE.

### 10.5 No Coverage Instrumentation for PolyMul or CBD Operations

**Problem:** The current monitoring infrastructure covers only NTT butterfly operations. The following cryptographic operations are **entirely outside the monitoring perimeter**:

| Operation | Location | Fault Impact |
|---|---|---|
| `mlk_poly_basemul_montgomery` | `poly.c` | Base-field polynomial multiplication in NTT domain |
| `cbd2` / `cbd3` (Centered Binomial Distribution sampling) | `cbd.c` | Randomness sampling for key generation |
| `mlk_poly_add` / `mlk_poly_sub` | `poly.c` | Polynomial addition/subtraction in decapsulation |
| SHA3 / SHAKE invocations | `fips202.c` | Hashing for key derivation, FO transform |

**Impact:** Fault injection into these operations will not be detected or rolled back by any existing mechanism. This is documented as **out of scope for Phase 1**, which focuses exclusively on NTT butterfly resilience.

---

## Appendix: Architecture Layer Mapping

The following maps the instrumentation components to the ASTRA-Sec 7-layer architectural model:

| Component | ASTRA-Sec Layer | Role |
|---|---|---|
| `mlk_poly_ntt_c`, `mlk_poly_invntt_tomont_c` | **L3** (Post-Quantum Services) | Core ML-KEM-768 NTT transform |
| `mlk_ntt_layer`, `mlk_ntt_butterfly_block` | **L3** | NTT layer and butterfly execution |
| Research hooks (`hook_mid_ntt_*`) | **L4** (Fault-Resilient Execution) | Observation and fault injection |
| `native_ntt_monitor_butterfly` | **L4** | TFIB dispatch and rollback trigger |
| `tfib_ref_monitor_ntt_butterfly` | **L4** | Dual-transform invariant checking (REF) |
| `tfib_meta_monitor_ntt_butterfly` | **L4** | Tag-augmented invariant checking (META) |
| `g_ntt_native_monitor` stats | **L7** (FDIR & Audit) | Real-time telemetry and coverage accounting |
| `tfib_ref_stats`, `tfib_meta_stats` | **L7** | SDC suppression verification, ground-station audit |

---

*End of architecture_trace.md — Phase 1 Coverage Document*
