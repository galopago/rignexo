# DSP efficiency for on-device Direwolf AFSK (quality-first)

**Audience:** implementer (binding when cited by a handoff).  
**Pillar:** A **good decoder** is the product goal. Realtime (`fifo_drop≈0`) is
**necessary but not sufficient**. Dropping samples to “keep up” while gutting
the algorithm so `ok` stays 0 is a **failed** outcome.

Architect owns which rung of the ladder is active in each handoff (D46.2+).

## Evidence already in hand

| Source | Fact |
| --- | --- |
| Tester S2R | Need ≥ **2.78×** vs `drain_n≈8634/s` @ Fs=24000 |
| Architect host bench | Hot path ~**83% convolve**, ~**8% push** (x86 `-O2`) |
| Architect host bench | Ring vs memmove speedup **0.93** → ring alone ≠ plan |
| Architect host bench | `no prefilter` ~**5.45×** clears timing — **but** hurts noise rejection |
| Direwolf Profile A | Prefilter ON by design; narrower BP “turns out better” |
| Direwolf source comment | Slow ARM: **decimate** (`-D2`/`-D3`) “little impact on decoding” |
| Direwolf `push_sample` | Comment: *“Future project? Can we do better than shifting each time?”* |
| M33 `-O2` asm | `conv` → `vfma.f32`; `push` → `memmove` libcall |

## Priority ladder (quality preserved → quality traded)

Apply **in order**. Do not jump to a lower rung while a higher one is open.
Every rung that changes numerics needs **offline `ok` A/B** vs the previous
rung (same WAV / fixture) before air CLOSE.

### Rung 1 — Identical math, cheaper mechanics (PREFERRED)

| Technique | What | When it works | When it fails / avoid |
| --- | --- | --- | --- |
| **Non-shifting FIR state** | Replace `memmove` push with ring index **or** CMSIS-style long state buffer so FIR output matches bit-for-bit (within float ulp) | Always for speed; Direwolf already asks for this | Broken index → wrong taps → silent quality death |
| **Keep `fcos256` / `fsin256` LUT** | Already Direwolf; do **not** call `sinf`/`cosf` per sample | Always | Regenerating sin every sample |
| **CMSIS-DSP `arm_fir_f32`** (or block FIR) | Same float coeffs as `gen_bandpass` / RRC; M33 FPU optimized | When CMSIS linked; coeffs copied exactly | Different coeff order/time-reverse mistakes |
| **Block drain** | Process N samples per core1 wake (amortize call overhead) | N small (e.g. 8–32) | Huge N → latency / USB starvation on other core |

**Architect decision for current handoff:** implement **Rung 1** first
(non-shifting state + keep LUTs; CMSIS FIR optional if already easy).

### Rung 2 — Tiny approximation, same structure

| Technique | What | OK if | Avoid if |
| --- | --- | --- | --- |
| **α-max-β-min** (or MagApprox) instead of `hypotf` | Cheaper magnitude | Same approx on mark **and** space; decision is relative | Using exact hypot on one path only |
| **No new sin LUT** | Direwolf 256-entry phase LUT is enough | — | Extra interpolated sin unless measured win |

### Rung 3 — Structure Direwolf already endorses for slow ARM

| Technique | What | Quality note |
| --- | --- | --- |
| **Decimate by 2 before demod** | ADC may stay 24 kHz; FIR/decimate → demod @ 12 kHz (10 samples/bit) | Upstream: *little impact on decoding* vs full rate; **better than killing prefilter** |
| Shorter **prefilter** (`pre_filter_len_sym` ↓) | Fewer taps, still BP | Offline `ok` must stay within agreed floor vs full taps |

### Rung 4 — Last resorts (explicit quality trade)

| Technique | Risk |
| --- | --- |
| **`use_prefilter=0`** | Loses BP noise rejection Direwolf relies on; only if Rung 1–3 fail timing **and** offline `ok` still acceptable vs Mode1/atest reference |
| Cut RRC width hard | More ISI |
| Cut Fs without anti-alias decimator | Alias trash → false bits |
| A+ ×9 before realtime | Multiplies cost; blocked |

**Do not** ship “realtime PASS / decode FAIL” as success.

## Float multiply “tricks” — honest limits

| Idea | Reality on RP2350 M33 + FPU |
| --- | --- |
| Replace every `float` MAC with shift/add | **Usually wrong** for FIR/RRC; destroys frequency response |
| Q15 CMSIS FIR | Can be faster; **must** match scale (`log2(numTaps)` headroom on fast Q15) or wraps → garbage decode |
| Multiply by 0.5 → shift | Only for exact powers of two in **integer** domain |
| CORDIC atan2 for phase profiles | Profile A uses hypot envelopes, not phase — irrelevant here |

**Rule:** Prefer **faster same math** (CMSIS f32 FIR, no memmove) over
**different math**. Fixed-point only with offline `ok` A/B and documented scale.

## Lookup tables — where they belong

| Use LUT | Do not LUT |
| --- | --- |
| LO sin/cos (already `fcos256`) | Entire FIR impulse response “baked” per sample rate without regen on param change |
| Optional quarter-wave sin for TX DDS (MicroModem-style) | Soft-decision strengths as coarse LUT instead of `m−G·s` |

## Acceptance mindset (D43 + quality)

| Gate | Meaning |
| --- | --- |
| `fifo_drop≈0`, `drain_n≈Fs` | Realtime — necessary |
| Offline `ok` ≥ prior rung (or ≥1 with documented floor) | Math not ruined |
| Air `kiss_ok≥1` on known-good digi | **Product** success |

Realtime without decode = **FAIL**, not a milestone to celebrate.
