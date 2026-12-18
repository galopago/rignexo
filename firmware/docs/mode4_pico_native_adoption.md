# Mode 4 = `pico-native` TNC (D87) — architecture

Normative contract. Supersedes the Mode-4 RX/TX implementation described in
[`opentnc_kiss_rx_port_architecture.md`](opentnc_kiss_rx_port_architecture.md)
(D83/D85). All agentic docs in this tree remain English.

**Human directive (2026-12-01):** the working Pico/Pico 2 TNC in
`/home/libertad/Desktop/repos/otnc/pico-native` **is** Mode 4. The only
intentional behavioural change is the LED: RIGNEXO's 4-pulse Mode-4 pattern on
`MODE_LED` (GPIO0) replaces the upstream status blink. RAM was already cut
there so it fits Pico and Pico 2; Pico (RP2040) likely needs soft float.

## 1. Source of truth (frozen snapshot)

| Item | Value |
| --- | --- |
| Tree | `/home/libertad/Desktop/repos/otnc/pico-native` (git: **untracked**, base OpenTNC `53dc99b1`) |
| Hash list | [`mode4_pico_native_snapshot.sha256`](mode4_pico_native_snapshot.sha256) — 41 files, `sha256sum -c` = **41 OK** at snapshot time |
| Image | `images/pico_native_tnc.uf2` sha256 `44be1d03318ea803afd6f66061dcfd9779498dd4902d9d6a70503987622ff693` (built 2026-12-01 17:57, `PICO_BOARD=pico2`, `PICO_PLATFORM=rp2350-arm-s`, `Release` = `-g -O3`, `-mfloat-abi=softfp -march=armv8-m.main+fp+dsp`, `CONFIG_FPU=1`) |
| "Works" status | **Human-attested** (2026-12-01): pico-native works as is. Not re-litigated. G0 below is a parallel numeric record, **not** a precondition for implementation. |

If the tree changes after this snapshot, the implementer re-takes the hash list
and notes it in the handoff before copying. Do not copy a moving target.

## 2. What was read and measured (facts)

Read line by line: `src/{main,afsk,kiss,hdlc_tx}.c`, `include/*`,
`shim/*`, `opentnc/demod.c` (Init + biquad branch), `opentnc/hdlc.c`
(`InitHDLC`, `TakeRawBit`, `TakeDataBit`, `ConsumeDataBit`,
`ConsumeReceiverBit`, `ConsumeSubbit`), `opentnc/biquad.c`, `CMakeLists.txt`.

**F1. Algorithmic code is upstream, not a port.** `diff -u` against
`/home/libertad/Desktop/repos/otnc/src`: `demod.c/h`, `biquad.c/h`, `dpll.c/h`,
`peak.c/h`, `hdlc.h`, `fp32.h`, `enums.h` — **empty diff**. `hdlc.c` — 3-line
diff only (`#include "kiss.h"` → local no-op `kiss_maybe_append_crc16`). The
full upstream `hdlc.c` (incl. FX.25 `TakeRawBit`, 8 contexts) is linked.

**F2. RIGNEXO D85 differs from F1 in these tool-verified ways**

| Item | pico-native (works) | RIGNEXO D85 (`ok=0` air) |
| --- | --- | --- |
| HDLC | upstream `hdlc.c`, `lockThreshold = tnc_state.lock_threshold = 20` | `otnc_hdlc.c` rewrite (10 032 B): `lockThreshold = 16` (`:146`), dedupe window `s_dedupe_*` 2400 bits (`:90-195`), no `TakeRawBit` |
| `biquad.c` coeffs | `<tgmath.h>` (`sin/cos` on `float` → `sinf/cosf`) | `<math.h>` (`sin/cos` on `float` → double) |
| DMA half buffer | `RX_HALF_SAMPLES 128`, ring bits 8 (256 B), `Demodulate(32)` per half | 1024 samples, ring 11 (2048 B), `Demodulate(256)` per buffer |
| Executor | core0: `afsk_rx_poll()` in main loop, DMA_IRQ_0 sets flags | core1 loop `afsk_demod_core1` → `otnc_adc_service()` |
| Build | `Release` `-O3` | `MinSizeRel` `-Os` (`build/rp2350/CMakeCache.txt`) |

**F3. Host A/B on identical input (this session).** Stream =
`mode1_adc_capture_20261130_174514.wav` → `tools/otnc_s1_offline.c`
`--dump-int16` → 4 608 000 int16 @ 38 400 Hz. RIGNEXO `otnc_*`: `ok=3`.
pico-native `Demodulate`+`hdlc.c`+`board_handle_samples` compiled on host
(`gcc -O2`, `CONFIG_FPU=1`, clock stub only), fed in chunks:

| chunk (samples) | `frames_cb` | decodes flat/highboost/highcut |
| ---: | ---: | --- |
| 128 | **3** | 3 / 0 / 0 |
| 1024 | **3** | 3 / 0 / 0 |
| 4096 | **3** | 3 / 0 / 0 |

⇒ On this input, demod+HDLC logic and block size are **equivalent** (3 = 3).
This does **not** isolate why D85 gave `ok=0` on air. No claim is made about
that cause. The decision (D87) is to stop carrying the divergent code, not to
assert which divergence mattered.

**F4. RAM (ELF `arm-none-eabi-size -A`, pico2 build).**
`.data` 6 136 + `.bss` 19 864 = **26 000 B** static; `.heap` 2 048 and
`.stack_dummy` 2 048 are SDK minimum reservations (**30 096 B** sum).
Largest: `modulator_buffer_0/1` 2 × 2 048 B, `tx_stream` 1 060 B, 8 ×
`hdlc_context_*` × 752 B (`0x2F0`) = 6 016 B, RX DMA 2 × 256 B.
RIGNEXO today: `.bss` **155 532 B** (rp2350), **78 368 B** (rp2040).
SRAM: 520 KiB (RP2350), 264 KiB (RP2040).

**F5. Pins (numeric identity).** pico-native `board_pins.h` ↔ RIGNEXO
`board_config.h`: TX GPIO **2** ↔ `BOARD_RADIO_AUDIO_OUT_GPIO` 2;
RX **28**/ADC **2** ↔ 28 / `BOARD_ADC_INPUT_INDEX` 2; PTT **14** ↔ 14;
PTT LED **27** ↔ `BOARD_TX_INDICATOR_GPIO` 27; STATUS **0** ↔
`BOARD_MODE_LED_GPIO` 0. PTT/LED active level 1 in both. No pin change.

**F6. Upstream defect relevant to RP2040.** `demod.c:946`
(`CONFIG_FPU==0` branch, highboost): `discrim_fp = abs(lowTone_fp) -
abs(lowTone_fp)` ≡ 0 ⇒ that chain never yields `bit=1`. Not edited (fidelity).

## 3. Decision

**D87.** Mode 4 firmware path = pico-native, copied **verbatim**, plus the
exhaustive delta list in §5. No other edits. No refactors, no renames of
symbols, no "improvements". The old Mode-4 RX/TX path is retired from the
build (§6).

## 4. File layout (implementer)

```text
src/mode4_tnc/
  opentnc/   <- pico-native/opentnc/*      (verbatim; hdlc.c includes its 3-line delta already)
  shim/      <- pico-native/shim/*         (verbatim)
  include/   <- pico-native/include/*      (verbatim; board_pins.h kept, see §5 D-3)
  src/
    afsk.c hdlc_tx.c kiss.c               <- verbatim except §5 D-1b
  mode4_tnc.c / mode4_tnc.h               <- NEW glue = pico-native main.c adapted (§5 D-1,D-2,D-4)
  LICENSE.opentnc                          <- GPL-3.0 notice (as `src/opentnc_rx/LICENSE.opentnc`)
```

Include search order for these sources **must** equal pico-native's:
`include`, `opentnc`, `shim` of `src/mode4_tnc/`. Two verified collision
sources: (a) inside pico-native, `kiss.h` exists in both `include/` (parser,
wins by order) and `shim/` (no-op `kiss_maybe_append_crc16`); (b) RIGNEXO
`src/opentnc_rx/` ships its own `biquad.h`/`fp32.h` (identical content today)
and is on the target include path (`CMakeLists.txt:69`) until §6 removal.
Gate **G2c** verifies resolution with `-M`; do not rely on "it compiles".
Compile defs: `CONFIG_FPU=1` (RP2350 hard-float path; also present on the
RP2040 compile line). Mode-4 sources compile at the image default
**`-Os`** (`CMAKE_BUILD_TYPE=MinSizeRel`, `-g -Os -DNDEBUG`). D87.1
(2026-12-18) withdrew the earlier `-O3` sentence: gcc never received
`-O3` (14/14 Mode-4 TUs, both chips, `-O3` count 0) and G1 air PASS
(`ov=0`, half steps 600–601 / 2 s, `dec=2`, 2 KISS) was measured on that
`-Os` image. pico-native’s own UF2 remains a `Release` `-O3` build; that
does not change the RIGNEXO as-built flag. Evidence:
`agent-workspaces/architect/note_D87_Os_closed_2026-12-18.md`.

## 5. Exhaustive allowed deltas (everything else must hash-match)

| ID | Where | Change | Reason |
| --- | --- | --- | --- |
| **D-1** | `main.c` → `mode4_tnc.c` | `on_hdlc_frame`: delete `gpio_xor_mask(1u << PIN_STATUS)`; call `mode_led_pio_set_af_good(true)` and arm hold `BOARD_MODE4_AF_HOLD_MS` (3000 ms). Main loop: delete the 500 ms `gpio_xor_mask` block; add `if (hold armed && time >= hold_until) mode_led_pio_set_af_good(false)`. Trigger = same callback = FCS-good `Flag()` (FCS-only semantics of D40.2 preserved). | **The requested LED change.** 4 pulses baseline 150/150; long OFF 250/50 for 3 s after a good frame (`mode_led_pio.c` unchanged). |
| **D-1b** | `src/afsk.c` `afsk_init` (`:709-711`) | delete `gpio_init/gpio_set_dir/gpio_put` of `PIN_STATUS` | GPIO0 is PIO1-owned after `mode_led_pio_start`; a later `gpio_init` would detach it from PIO. |
| **D-2** | `main.c` → `mode4_tnc.c` | remove `stdio_init_all()`; `main()` → `mode4_init()` (kiss parser init, `afsk_init`, `afsk_set_rx_callback`, `afsk_rx_start`) + `mode4_task()` (body of the `while(true)` minus `tud_task()` and LED). `tud_task()` stays in RIGNEXO `main.c`. Keep `#boot`/`#dbg` text, CDC writes (`tud_cdc_*`, itf 0) unchanged. | RIGNEXO owns `tusb_init` and descriptors; SDK stdio-USB would be a second TinyUSB owner. `#dbg` is the tester evidence channel. |
| **D-3** | `include/board_pins.h` | none. Values already equal `board_config.h` (F5); no assert, no new code. | Pico-native works as is. |
| **D-4** | `src/main.c` (RIGNEXO) | Mode-4 branch calls `mode4_init()/mode4_task()` instead of `kiss_cdc_init/afsk_init/afsk_task`; `tud_umount_cb` Mode-4 branch calls `ptt_force_inactive()` (already called) and no `afsk_shutdown`. | Wiring only. |
| **D-5** | `CMakeLists.txt` | add `src/mode4_tnc/**` sources + include dirs; `CONFIG_FPU=1`; link `hardware_gpio hardware_timer hardware_clocks` if missing (pico-native links `hardware_{adc,pwm,dma,gpio,timer,clocks}`). Optimisation stays the image `-Os` (D87.1). A leftover `COMPILE_OPTIONS "-O3"` does not reach gcc and is not a functional delta. | Build. |

Not deltas, and must not be touched: ADC (`adc_fifo_setup(true,true,1,true,false)`,
`adc_set_clkdiv(48000000.0f/38400-1.0f)`=1249), 128/ring-8 DMA, shared
`DMA_IRQ_0`, boxcar ÷4, TX PWM DDS + 2 × 2048 B ping-pong, `txdelay` clamp
≥250 ms (`afsk.c:430-433`), KISS defaults (txdelay 50, p 63, slottime 10,
txtail 5), CDC-connected gating of frame output. Core1 is **not** used in
Mode 4. RTS does not key PTT in Mode 4 (`cdc_line_state.c` returns early when
`!device_mode_is_composite()`).

Behaviour that changes for existing Mode-4 users (stated, not an excuse):
default TXDELAY 300 ms → pico-native 500 ms with 250 ms floor; `RGNX ...`
ASCII commands (STAT/CLR/AIRREC/...) disappear; `#dbg` replaces STAT.

## 6. Retired from the Mode-4 build

Remove from `CMakeLists.txt` sources (files stay in git; history is the
rollback): `src/afsk_bell202.c`, `src/opentnc_rx/*`, `src/kiss_cdc.c`,
`src/hdlc_ax25.c`, and `src/bitcap.c` **iff** `grep` shows no Modes 1–3 caller.
Implementer must `grep` every symbol still referenced by Modes 1–3 before
removal and record the result. `tools/` and `build-host/` harnesses that
compile `src/opentnc_rx` keep working (they carry their own source lists).
The pending removal of `RGNX OTNC INJECT` (D86) is absorbed: the code leaves
the build with `kiss_cdc.c`/`afsk_bell202.c`/`otnc_adc.c`.

## 7. Pico budget box (RP2350, primary board)

| Quantity | Value | Basis |
| --- | --- | --- |
| ADC rate / halves | 38 400 Hz / **300 halves/s**, 128 samples → 32 demod samples each | `afsk.c:42-44`, boxcar ÷4 |
| Demod sample period | 104.17 µs | 1/9600 |
| Cycles / demod sample @150 MHz | 15 625 | arithmetic |
| Float ops / demod sample | **≈120** (12 biquads × 9 = 108 from `biquad.c:26-28`, +≈12 discriminators/convert/compare) | hand count, not measured |
| Static RAM added | 26 000 B (+4 096 reserved) of 532 480 B | F4 |
| Required measurement | `ov=0` over ≥120 s (`#dbg`), `half` rate 300 ± 1.5 /s | G0/G1 |

Budget is satisfied on RP2350 by the existence of the air-proven image
(human attestation) and is **verified** by `ov=0` in G0/G1, not by the
estimate.

## 8. RP2040 (Pico) — gated, not handed for construction yet

No RP2040 build of pico-native exists in
`/home/libertad/Desktop/repos/otnc/pico-native/build` (`PICO_BOARD=pico2`
only), so the "works" attestation covers RP2350 only. RP2040 stays out of
`M4_PICO_NATIVE1` until R0 gives numbers.

Arithmetic bound (not a measurement): RP2040 @125 MHz = **13 021** cycles per
demod sample; ≈120 soft-float ops ⇒ ≤ **108 cycles/op** average including
loop and call overhead, with no margin for USB/DMA IRQ. Upstream states soft
float is "too slow on this platform" and fixed point costs ~20 % CPU per
demodulator (`demod.c:883-888`).

Gate **R0 (tester, before any RP2040 code):** build the **unmodified**
pico-native with `-DPICO_BOARD=pico` (host build is a tester duty), flash an
RP2040-Zero, 120 s soak with the same radio: record `ov`, `half/s`, `dec`.
`ov>0` or `half/s < 298.5` ⇒ over budget. Then, and only then, the architect
picks from the non-catastrophic ladder already present upstream:

1. `CONFIG_FPU=0` (fixed-point `iterate_biquad_fp`, upstream-authored); note F6:
   highboost chain is dead there, effective chains = 2 (≈ 2 × 20 % per
   upstream comment — still to be measured).
2. Same, with the dead highboost chain compiled out (identical decisions,
   less CPU).

No other RP2040 variant is authorised.

## 9. Acceptance gates (all numeric; tester unless noted)

| Gate | Check | Pass |
| --- | --- | --- |
| **G0** (parallel record, non-blocking) | Flash the UF2 hash in §1 on the RP2350-Zero test board, 120 s on the same live radio stimulus (no inject, D86). Read `#dbg` every 2 s. | Record `ov`, `half` delta/120 s (expect 36 000 ± 180), `dec`, UF2 hash. Gives the baseline numbers G1 is compared against. |
| **G1** | Same soak with RIGNEXO Mode-4 image | same numbers as G0 (`ov=0`, 300 ±1.5 halves/s) and `dec` sum ≥ 1; ≥ 1 KISS data frame on the CDC (host capture, count in log) |
| **G2a** | `sha256sum` of every copied file vs `mode4_pico_native_snapshot.sha256` | all OK except the files in §5 (`afsk.c` D-1b only; `main.c` not copied) |
| **G2b** | `diff -u` of `afsk.c` vs snapshot | exactly the 3-line D-1b hunk |
| **G2c** | `-M` dependency output of every `src/mode4_tnc/**/*.c` | every `kiss.h hdlc.h board.h ax25.h globals.h layer2.h` resolves under `src/mode4_tnc/` |
| **G3** | Link map: `.data+.bss` for rp2350 and rp2040 builds | numbers recorded; both link; rp2350 ≤ 532 480 B (physical) |
| **G4** | Modes 1–3: `lsusb -v` descriptor dump before/after | byte-identical |
| **G5** | LED (human visual + camera slow-mo if available) | idle: 4 pulses per period, baseline OFF/GAP 150/150 ms; after a good frame: OFF 250 / GAP 50 for 3000 ms then baseline; during TX the pattern is not interrupted |

Evidence rules: `docs/measurement_evidence_hard_rule.md`,
`docs/no_adc_inject_hard_rule.md`, `docs/air_af_arrival_closed_hard_rule.md`,
`docs/fixture_not_product_truth.md` all apply. No PASS without the numbers in
G0/G1.

## 10. Licence

pico-native files carry `SPDX-License-Identifier: GPL-3.0-only` (AE6EO
OpenTNC derivative). The RIGNEXO image will contain them: keep SPDX headers
byte-identical (G2a enforces this) and ship `LICENSE.opentnc`. Whether the
combined binary's distribution terms are acceptable is a **human** decision,
recorded here as open: not decided by the architect.

## 11. Non-goals

No change to the demodulators, HDLC, FX.25 code, KISS framing, PWM TX, DMA
sizes, USB descriptors, mode-switch logic, Modes 1–3, or `mode_led_pio.c`.
No `RGNX` command reimplementation. No ADC/bit injection. No RP2040 code
before R0.
