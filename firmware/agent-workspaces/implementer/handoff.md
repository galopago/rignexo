# Implementer handoff — host scripts off TinyUSB product strings

```text
Date: 2026-12-18
Status: CODE LANDED — scripts and BUILD.md host note. USB descriptors already RIGNEXO.
```

`src/usb_descriptors.c` already enumerates as manufacturer `RIGNEXO`, product `RIGNEXO interface` (modes 1–3) or `RIGNEXO KISS TNC` (mode 4). Artefacts are `rignexo-<chip>`.

Still looked for the TinyUSB example names:
- `scripts/check_serial.sh`
- `scripts/test_rts.sh`
- `scripts/run_rxplan_airrec_soak.sh`
- `scripts/99-rp2350-hf.rules` (also only matched PID `4011`)

Scripts now match `usb-RIGNEXO_RIGNEXO_interface_*-if03` and `usb-RIGNEXO_RIGNEXO_KISS_TNC_*-if00`, and the udev rule covers `4011`, `4091`, `4101`. TinyUSB remains the USB stack and the build clone; those references stay.

Architect docs still describe lineage: `TECHNICAL_DEFINITIONS.md`, `docs/architecture.md`. Not edited here.

# Implementer handoff — D87.1 dead `-O3` line (hygiene, not urgent)

```text
ID: RGNX_FW_M4_PICO_NATIVE1_OS
Date: 2026-12-18
Status: CODE LANDED — COMPILE_OPTIONS "-O3" removed. CONFIG_FPU=1 and includes kept. Not rebuilt here.
Contract: docs/mode4_pico_native_adoption.md D87.1
Note: agent-workspaces/architect/note_D87_Os_closed_2026-12-18.md
```

`CMakeLists.txt` still sets `COMPILE_OPTIONS "-O3"` on the 14 Mode-4
sources. gcc does not receive it: tester and architect both measured
`-Os` only, `-O3` count 0, both chips. G1 already passed on that `-Os`
image.

Do: delete only the `COMPILE_OPTIONS "-O3"` line. Keep
`COMPILE_DEFINITIONS "CONFIG_FPU=1"` and the include directories.

Do not: change `CMAKE_BUILD_TYPE`, add `-O3` by another CMake form, or
retune Mode 4. After the edit the compile line must still be `-Os` and
`-O3` count 0. No flash required for this hygiene.

# Implementer handoff — binary name `rignexo-<chip>`

```text
Date: 2026-12-18
Status: CODE LANDED — not rebuilt here
Human: rename artefacts to match the project; chose rignexo-rp2350 / rignexo-rp2040
```

`PROJECT_NAME` was the TinyUSB example `rpi_pico_composite_sound_serial`. CMake now sets it from `CHIP` (`build.sh` passes `-DCHIP`). Outputs:

- `build/rp2350/rignexo-rp2350.{uf2,elf,bin,hex,map}`
- `build/rp2040/rignexo-rp2040.{uf2,elf,bin,hex,map}`

`scripts/flash.sh` reads the new UF2 name. An old CMake cache keeps the previous target name until `build/<chip>` is reconfigured (`rm -rf build/rp2350 build/rp2040` then `./scripts/build.sh`).

Architect doc still lists the old path: `docs/architecture.md` lines 98, 104, 274. Tester procedure: `agent-workspaces/tester/procedures.md`.

```bash
rm -rf build/rp2350 build/rp2040
./scripts/build.sh
CHIP=rp2040 ./scripts/build.sh
```

# Implementer handoff — `M4_PICO_NATIVE1`

```text
ID: RGNX_FW_M4_PICO_NATIVE1
Date: 2026-12-01
Status: CODE LANDED — include path fixed after build FAIL 2026-12-01 (mode4_tnc.h). Not flashed.
Contract: docs/mode4_pico_native_adoption.md (D87)
Chip: RP2350 only. CONFIG_FPU=1, per-source -O3.
```

Snapshot `sha256sum -c` on `/home/libertad/Desktop/repos/otnc/pico-native`: **41 OK**.

Copied under `src/mode4_tnc/{include,opentnc,shim,src}`. Re-hash of the copies vs `docs/mode4_pico_native_snapshot.sha256`: **OK** except `src/afsk.c` (D-1b). `src/main.c` was not copied (D-2, becomes `mode4_tnc.c`).

`diff -u` pico-native `src/afsk.c` vs `src/mode4_tnc/src/afsk.c` is only:

```diff
-  gpio_init(PIN_STATUS);
-  gpio_set_dir(PIN_STATUS, GPIO_OUT);
-  gpio_put(PIN_STATUS, 1);
```

## Wiring beyond the copied tree

| Delta | File |
| --- | --- |
| D-1, D-2 | `src/mode4_tnc/mode4_tnc.c` — no `stdio_init_all`, no `tud_task`, no 500 ms `gpio_xor_mask`. FCS-good → `mode_led_pio_set_af_good(true)` + hold `BOARD_MODE4_AF_HOLD_MS` (3000). |
| D-4 | `src/main.c` Mode-4 branch: `mode4_init` / `mode4_task`. Unmount does not call `afsk_shutdown`. `ptt_force_inactive()` stays. |
| D-5 | `CMakeLists.txt` sources, include order `include;opentnc;shim`, `-O3`, `CONFIG_FPU=1`, link `hardware_gpio`, `hardware_timer`, `hardware_clocks`. |
| CDC owner | `src/cdc_app.c`: Mode 4 returns before `tud_cdc_n_read`. Otherwise the callback drains the FIFO and `mode4_task` never sees KISS, and `kiss_cdc_feed` would not link. |

## §6 grep (Modes 1–3)

Searched the files that stay linked (`main.c`, `cdc_app.c`, `audio_*.c`, `cat_kenwood.c`, `cdc_line_state.c`, `uac2_app.c`, `usb_descriptors.c`, `vox.c`, `mode_led_pio.c`, `mode_store.c`, `ptt.c`, `mode4_tnc/`): no call to `kiss_cdc_*`, `afsk_task`, `afsk_shutdown`, `rx_capture_*`, `airrec_*`, `bitcap_*`, `hdlc_ax25`.

Callers of `src/aprs_rx/**` were only `kiss_cdc.c` and `afsk_bell202.c`. `airrec.c` calls `afsk_dw_rx_suspend_for_capture`; `rx_decode.c` calls `kiss_cdc_send_frame`. Those TUs are off the device link with the §6 files. Sources stay in git. `bitcap.c` has no Modes 1–3 caller.

Removed from the link: `afsk_bell202.c`, `kiss_cdc.c`, `hdlc_ax25.c`, `bitcap.c`, `opentnc_rx/*`, `aprs_rx/**`.

## Not claimed

No build, no flash, no `ov` / `half` / `dec`. Tester gates G1–G5. G0 is parallel and not a blocker.

```bash
CHIP=rp2350 ./scripts/build.sh
./scripts/flash.sh
```

`#dbg` every 2 s: `ov`, `half` (300 ± 1.5 /s over ≥120 s), `dec` sum ≥ 1, and ≥ 1 KISS data frame on CDC.

## Architect spec (kept)

```text
ID: RGNX_FW_M4_PICO_NATIVE1
Date: 2026-12-01
Status: PENDING — ready to implement. pico-native works as is (human).
        Tester G0 runs in parallel as a baseline record, not a blocker.
        Chip: RP2350 only.
Contract: docs/mode4_pico_native_adoption.md (D87). Read it fully first.
```

Objective: Mode 4 = `/home/libertad/Desktop/repos/otnc/pico-native`, copied
verbatim; only the LED (and USB/stdio ownership) differ.

Do:

1. `cd <pico-native> && grep -v '^#' <rignexo>/docs/mode4_pico_native_snapshot.sha256 | sha256sum -c -`
   must print 41 OK. If not, stop and tell the architect (tree moved).
2. Create `src/mode4_tnc/{opentnc,shim,include,src}` by copying; add
   `mode4_tnc.c/.h` (glue) and `LICENSE.opentnc`. Apply **only** deltas
   D-1, D-1b, D-2, D-3, D-4, D-5 of §5. Everything else byte-identical.
3. `CMakeLists.txt`: add sources, include dirs `include opentnc shim` of
   `src/mode4_tnc/` for those sources, `CONFIG_FPU=1` (RP2350), per-source
   `-O3`; remove the §6 files from the build after a recorded `grep` that
   Modes 1–3 do not reference them.
4. `src/main.c` Mode-4 branch → `mode4_init()` / `mode4_task()`; keep
   `tud_task()` in `main.c`.
5. Record in this file: list of files copied with sha256, the exact diff of
   `afsk.c` (must be the D-1b hunk only), the `grep` of removed symbols, and
   suggested (not executed) commands: `CHIP=rp2350 ./scripts/build.sh`.

Do not: reimplement, "tidy", rename or add anything to pico-native code
(no asserts, no extra checks, no refactors); touch demodulators/HDLC/KISS/TX/DMA sizes/ADC setup; add `RGNX`
commands; add any inject path (D86); use core1 in Mode 4; build for RP2040
(gated by R0); compile, flash or run hardware (tester).

Acceptance: tester gates G1–G5 in the contract. No PASS without the numbers.

---

# Prior — `OTNC_BUF200` WITHDRAWN

```text
ID: RGNX_FW_APRS_OTNC_BUF200
Date: 2026-11-30
Status: WITHDRAWN — not a 100% cause of ok=0. Do not implement as a fix.
```

`adjust_buffer_size` in OpenTNC `tnc_common.c` is not in our ADC setup.
`CONFIG_BUFFER_COMPLETION_RATE` default is **200**. At 38400 sps × 2 B:

```text
byte_limit = 76800/200 = 384
2048 → 1024 → 512 → 256 bytes, ring 11 → 8
```

Live DMA buffer is **256 bytes / 128 int16**, not 2048 / 1024.
`handle_samples` then demodulates **32** samples. Two buffers, **512** B RAM.

Copy that function. Do not invent another size. Do not mask bit 15.
Do not touch biquads, HDLC, or `adc_set_clkdiv(1249)`.

This does **not** assert live `ok≥1`. HDLC state already survives
across buffers. Acceptance is the size above in `src/`, nothing else.

## Prior — `OTNC_ADC_WORD1` WITHDRAWN

```text
ID: RGNX_FW_APRS_OTNC_ADC_WORD1
Date: 2026-11-30
Status: WITHDRAWN — not in OpenTNC biquad path. Do not implement.
```

OpenTNC `board_common_rp.c` calls `adc_fifo_setup(..., true /* flag bad conversions */, 0)`.
`Demodulate` biquad does `nativeSigned = *samples` with no `& 0x0FFF`.
The `0x8000` test is only in the other demodulators. Do not mask.

## Rejected text

Mode1 stored `adc_hw->result` (bits 11:0). Mode4 DMA uses
`adc_fifo_setup(true, true, 1, true, 0)`, so bit 15 is `ADC_FIFO_ERR`
(`0x8000`). `otnc_rx_handle_block` sums that `int16` with no mask. A set
bit 15 is `code - 32768` into the biquad.

## Change

In the DMA fill path, before the sum of 4:

- the audio word is `sample & 0x0FFF`
- `adc_fifo_setup` error-in-fifo argument is **false** (same bits as
  `adc_hw->result`)

Do not change `adc_set_clkdiv(1249)`, the DMA buffers, the biquads, or
the HDLC. Do not add an inject path.

## Budget

One AND per sample. RAM unchanged.

## Prior — `OTNC_INJECT1` WITHDRAWN (D86)

```text
ID: RGNX_FW_APRS_OTNC_INJECT1
Date: 2026-11-30
Status: WITHDRAWN — do not flash, do not run
Normative: docs/no_adc_inject_hard_rule.md
```

Human: the ADC is on a radio that already delivered frames. Injecting the
WAV into `s_set0` is not a test. `RGNX OTNC INJECT` must not be used.
Removal of that command is pending for a later implementer pass; it is
not the current task.

## Withdrawn spec (do not execute)

## What landed

Same integers the host passes to `otnc_rx_handle_block`, written into `s_set0`, then that function. ADC stopped for the transfer. Demod and `adc_set_clkdiv` untouched.

| Piece | Where |
| --- | --- |
| `--dump-int16 FILE` before the in-place average | `tools/otnc_s1_offline.c` |
| `RGNX OTNC INJECT <nbytes>` | `src/kiss_cdc.c` |
| raw CDC, `0xC0` not a KISS end | `kiss_cdc_feed` while `s_inject_left > 0` |
| copy into `s_set0`, `otnc_rx_handle_block(1024)` | `otnc_adc_inject_bytes` |
| length other than **9216000** | `RGNX OTNC INJECT ERR` |
| counters | `otnc_rx_dbg_clear` at prepare; END line from `otnc_rx_dbg_get` |

END line: `RGNX OTNC INJECT END ok= bad_fcs= bits= samples=` with `samples=4608000`.

Host reference (one `handle_block` of the whole stream): **ok=3**, **bad_fcs=1932**, **bits=131634**. Device path is **4500** calls of 1024, which is the live DMA entry. `otnc_demodulate` stores `peak` once per call. That is not retuned here. Accept line below is void. Do not run it.

## Tester

Do not flash and do not send `RGNX OTNC INJECT`. D86.

## Architect spec (withdrawn, kept below so the diff stays readable)

Inject the WAV that already scores **ok=3** into the same buffer the DMA
fills, then call the same `otnc_rx_handle_block` the core1 loop calls.
The Pico must not resample and must not read the ADC during the inject.

## File and integers

Source WAV (48 kHz S16 mono, 5 760 000 samples):

`agent-workspaces/tester/live_logs/mode1_adc_capture_20261130_174514.wav`

Host reference on that file (`tools/otnc_s1_offline.c`): **ok=3**,
**bad_fcs=1932**, **bits=131634**.

The bytes that enter `otnc_rx_handle_block` on the host are, in this order,
already implemented in that tool — do not write a second converter:

1. `v = pcm/16 + 2048`, saturate to 0…4095 (undoes Mode1 `(adc−2048)<<4`).
2. Existing linear resample 48000→38400 (`feed_to_otnc`). Output length is
   **4 608 000** int16 = **9 216 000** bytes = **4500** blocks of 1024.
   `4608000 % 1024 = 0`.

Add a dump of that exact `int16` stream (the pointer passed to
`otnc_rx_handle_block`, before the in-place average). Little-endian.
No header. The device reads this stream and nothing else.

## Device path

Point of injection: the 1024-sample buffer in `otnc_adc_service`
(`s_set0` / the buffer passed to `otnc_rx_handle_block`). Not a new
demod entry. Not `adc_read`. Not the Bresenham alarm.

On `RGNX OTNC INJECT <nbytes>` (ASCII line, same parser as `RGNX STAT`):

1. `otnc_adc_stop()` so DMA cannot write the buffer.
2. `otnc_rx_reset()` so biquad / HDLC / mean start clean.
3. Reply `RGNX OTNC INJECT BEGIN nbytes=<n>\n`.
4. Read exactly `<n>` raw bytes from CDC. While this read is active, do
   not parse those bytes as KISS or as ASCII (`0xC0` inside the samples
   must not end a frame).
5. Every 1024 int16 (2048 bytes), copy into that buffer and call
   `otnc_rx_handle_block(buf, 1024)` once. No average outside that
   function. No gain. No second resample.
6. Reply `RGNX OTNC INJECT END ok= bad_fcs= bits= samples=\n` using the
   existing HDLC counters. Then start the ADC again (`otnc_adc_start`).

`<nbytes>` for this WAV’s stream is **9216000**. Reject any other length
for this test with `RGNX OTNC INJECT ERR`.

RAM: reuse the existing 2048-byte DMA buffer. Do not store the file.

## Pico budget

| Item | Number |
| --- | --- |
| Extra RAM | 0 (reuse 1024×int16) |
| Work per block | same `otnc_rx_handle_block(1024)` as live DMA |
| Stream | 9 216 000 bytes once, not realtime |

## Accept

Device `ok` on this stream is **3**, same as the host on the same
integers. Record `bad_fcs` and `bits` next to the host
1932 / 131634. If `ok` is not 3, stop. Do not retune the demod in
this task.

## Non-goals

No live-air change. No new biquad. No `adc_set_clkdiv` edit. TX stays.

## Prior — `OTNC_ADC_CLKDIV1` (D85)

```text
ID: RGNX_FW_APRS_OTNC_ADC_CLKDIV1
Date: 2026-11-30
Status: CODE LANDED — sampler matches OpenTNC table; no air claim
Normative: docs/opentnc_kiss_rx_port_architecture.md § Sampler fidelity
```

## What changed

RX sample clock is no longer `afsk_rx_alarm_cb` / `adc_read()`.

| OpenTNC call | Where |
| --- | --- |
| `adc_set_clkdiv(1249)` | `src/opentnc_rx/otnc_adc.c` |
| `adc_fifo_setup(true, true, 1, true, 0)` | same |
| 2× DMA `DREQ_ADC` `DMA_SIZE_16` chain + ring 11 | same |
| buffers 1024×int16, aligned 2048 | same |
| IRQ sets ready only | `otnc_adc_irq` |
| core1: one `otnc_rx_handle_block` of 1024 → demod 256 | `afsk_demod_core1` |
| STAT `dma_overrun` | `RGNXDBG Lotnc` |

TX alarm (`afsk_tx_alarm_cb`) unchanged. AIRREC still stops this ADC (`otnc_adc_stop`) before its own capture.

## Not claimed

Offline WAV ok does not close D85. No live `ok` number from this change. Tester flashes.

```bash
./scripts/build.sh && ./scripts/flash.sh
# STAT: rx=otnc adc_fs=38400 demod_fs=9600 decim=4 clkdiv=1249 dma_overrun=
```

## Prior — `RXPLAN_OTNC_KISS1` (D83)

```text
ID: RGNX_FW_APRS_RXPLAN_OTNC_KISS1
Date: 2026-11-28
Status: CODE LANDED — offline AIRREC floor FAIL; WA8LMF PASS
Normative: docs/opentnc_kiss_rx_port_architecture.md
```

## Done

1. OpenTNC demod-4 (biquad×3 + 3×HDLC) under `src/opentnc_rx/` (GPL-3.0)
2. Mode-4 live RX @ **38400→avg×4→9600**; DW unlinked from device
3. FCS OK → existing KISS queue (`afsk_on_rx_frame`)
4. STAT `rx=otnc adc_fs=38400 demod_fs=9600 decim=4`
5. TX unchanged

## Pico budget (from architect box)

| Field | Value |
| --- | ---: |
| ADC / demod | 38400 / 9600 |
| Proof | OpenTNC on Pico; WA8LMF host **ok=100** (T03) |
| RAM | No 34 KB AX.25 heap; OTNC biquad state ≪ DW `s_D` |

## Offline evidence

| AF | ok | Gate |
| --- | ---: | --- |
| WA8LMF `03_100_mice_flat.wav` | **100** | PASS |
| WA8LMF `02_100_mice_deemph.wav` | **927** | PASS |
| AIRREC `airrec_20261126_040303.u16` | **0** | **FAIL** (architect floor) |

Level A/B on AIRREC (raw12 / <<3 / <<4 / <<5) all ok=0. Port is not
“deaf” (WA8LMF 100/100). AIRREC digi that DW decoded is **not** transferring
through OTNC offline — escalate to architect (floor vs AF class).

## READY?

**Not READY** under written AIRREC `ok≥1` floor.  
Code is ready for tester **device** build when architect accepts WA8LMF as
offline gate or amends AIRREC requirement.

## Tester cmds (when unblocked)

```bash
./scripts/build.sh && ./scripts/flash.sh
```
