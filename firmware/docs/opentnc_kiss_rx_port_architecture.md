# OpenTNC → Mode 4 KISS RX Port (architecture)

> **SUPERSEDED by D87 (2026-12-01)** — see
> [`mode4_pico_native_adoption.md`](mode4_pico_native_adoption.md). Mode 4 is
> now the `pico-native` TNC. The sampler tables below (D85) are **historical**:
> the 256 B / ring 8 / 128-sample numbers in this file describe
> `adjust_buffer_size` output and match pico-native's `RX_HALF_SAMPLES 128`,
> but the code that landed under D85 used 1024 samples / ring 11 and
> `OTNC_BUF200` was withdrawn. Do not implement from this file.

Normative implementer contract for replacing the Mode‑4 **receive** demod
with the **proven AE6EO OpenTNC** Bell‑202 path, **without Zephyr**, keeping
RIGNEXO **TX** and **KISS CDC** as they are.

**Upstream reference (local mirror):**  
`/home/libertad/Desktop/repos/tnc-comparison/opentnc`  
(upstream: `https://gitlab.com/davidplatt/opentnc.git`, firmware **v8.2.1**,
GPL‑3.0).

**Human product lock:** no WiFi; no on‑device AX.25 connected mode / digipeat /
AGW / routing. Device = **KISS modem**. Forget prior Direwolf/CORR Mode‑4 RX
as the product demod.

All agentic docs in this tree remain English.

## Why this path (metrics, not guesses)

| Fact | Number / source |
| --- | --- |
| OpenTNC runs on Raspberry Pi Pico / Pico 2 | UF2 images + boards `rpi_pico*.conf` |
| Author CPU note (demod 4) | STM32F411 ~**<10% CPU per biquad demod**; RP2040 @125 MHz fixed‑point ~**20% CPU per demod** (`demod.c` comments) |
| Pico 2 / RP2350 | `CONFIG_FPU=y` → use **float** biquad path (same as OpenTNC Pico2) |
| WA8LMF track 2 (author) | Pico ~**920–950** frames; STM32 up to ~**970** (`Documentation/Technical.md`, `Features.md`) |
| RIGNEXO AF arrival | AIRREC + atest **4/4** (CLOSED) — front‑end not the excuse |
| RIGNEXO Direwolf @24 kHz | Pegged **43.77 µs** > **41.67 µs** budget — abandoned for Mode‑4 RX |

Existence of OpenTNC on Pico **is** the realtime budget proof for **this**
algorithm + **this** sample chain. Do not re‑invent Fs/tap guesses.

## Non‑goals (MUST NOT port)

- Zephyr kernel / DT / `k_sem` / USB stack / WiFi  
- Console TNC‑2, connected AX.25, digipeater, FX.25, IL2P, AGWPE, Damask  
- OpenTNC **TX** modulators (PWM / delta‑sigma) — RIGNEXO TX stays  
- Direwolf Profile A / CORR as Mode‑4 RX  

## Goals (MUST)

1. Mode‑4 RX samples ADC like OpenTNC: **38400** sps → boxcar **÷4** → **9600** sps into demod.  
2. Demodulator **#4 only**: `BIQUAD_FILTER_DEMODULATOR` with **three** EQ chains (flat / highboost / highcut) and **three** HDLC receivers in parallel — same structure as `demod.c`.  
3. On FCS‑OK frame: deliver payload to existing **KISS CDC** path (host).  
4. No Zephyr link; Pico SDK + existing Mode‑4 USB.  
5. GPL‑3.0 attribution for vendored OpenTNC files (human accepts GPL for this product).

## Normative rates and constants (copy from OpenTNC `board.h`)

```text
BAUDRATE           = 1200
LOW_TONE           = 1200
HIGH_TONE          = 2200
SLICES_PER_BIT     = 8
OVERSAMPLING       = 4
SAMPLES_PER_BAUD   = 32          /* 8 * 4 */
SAMPLES_PER_SECOND = 38400       /* ADC rate */
Demod input rate   = 9600        /* after average of OVERSAMPLING samples */
```

ADC clock on RP (OpenTNC `board_common_rp.c`):

```text
adc_set_clkdiv((48000000.0f / 38400) - 1);
```

Downsample before demod (OpenTNC `handle_samples`, default demod):

```text
for i = 0; i < count; i += 4:
  out = (s[i]+s[i+1]+s[i+2]+s[i+3]) / 4
Demodulate(out[], count/4)
```

Biquad design Fs for demod‑4 chains: **9600.0** (see `InitDemodulator` in
`demod.c` — flat/highboost/highcut). Do **not** retune to 24 kHz.

## Module boundary

```text
GPIO28 (pin only; ADC engine is OpenTNC's)
    → adc_set_clkdiv(1249) + FIFO + DMA double buffer   /* board_common_rp.c */
    → handle_samples: average×4 → 9600                  /* one Demodulate per buffer */
    → Demodulate biquad×3 → ConsumeSubbit×3
    → on FRAME_OK: kiss_cdc_send_frame(payload)
TX path: unchanged (BOARD_AFSK_* TX @ 9600). Do not port their modulator.
```

## Sampler fidelity (D85) — not optional

Human 2026-11-30: same chip, same external hardware; pins may differ. No
Zephyr. RX sample clock and demod timing stay those of OpenTNC
`board_common_rp.c` / `board_common_rp2350.c` / `demod.c`
(`BIQUAD_FILTER_DEMODULATOR`). A software alarm that only matches the
**average** rate is not that source.

Copied from `board_common_rp.c` `init_adc` / `Configure_ADC_DMA` /
`board_enable_rx` and from `board.h` (`CONFIG_ADC_BUFFER_BYTES_LOGARITHM=11`
on `boards/rpi_pico2_rp2350a_m33.conf`):

| Item | Value |
| --- | --- |
| `adc_set_clkdiv` | `(48000000/38400)-1` = **1249** |
| Period | 1250 cycles of the 48 MHz ADC clock = **26.0417 µs** |
| `adc_fifo_setup` | enable, DREQ, threshold 1, error flag on, shift 0 |
| Error bit | `0x8000` in the 16-bit FIFO word |
| Sample type | `int16_t` (`input_sample`) |
| DMA | 2 channels, `DREQ_ADC`, `DMA_SIZE_16`, read `&adc_hw->fifo` no increment, write increment, chain to the other channel, ring |
| Ring bits / buffer | Start at logarithm 11 (2048 B). Then `adjust_buffer_size` (`tnc_common.c`) with `CONFIG_BUFFER_COMPLETION_RATE` default **200**. `76800/200 = 384` B limit → buffer **256** B, ring **8**, **128** samples |
| RAM | 2 × 256 = **512** bytes |
| `adc_run(true)` | free-running; DMA IRQ does **not** call `Demodulate` |
| Block time | 128/38400 = **3.333 ms**. At 150 MHz that is **5.00×10⁵** cycles before the other buffer fills |
| `handle_samples` | average ×4, then **one** `Demodulate` of **32** samples |

Zephyr `k_sem_give` in the DMA IRQ becomes a ready-flag drained by the
existing core1 loop. That is the only OS substitution on this path.

**Forbidden on the RX sample path:** `add_alarm_in_us`, Bresenham
`AFSK_RX_BASE_US`, `adc_read()` / `START_ONCE` as the sample clock, the
software RX FIFO as a stand-in for the ADC FIFO, and `otnc_demodulate`
every 64 samples. The current tree has none of `adc_set_clkdiv`,
`adc_fifo_setup`, or DMA (grep of `src/` empty). That is the deviation
to remove, not a second sampler design.

Demod source stays the float BIQUAD branch (`fabsf(low)−fabsf(high)` on
flat; `low²−high²` on highboost and highcut; `IIR_FILTER` mean damping
256). Do not retune coefficients. Do not change `bitCaptureTime` (5) or
`votingComparison` unless upstream `hdlc.c` for this demod differs and
the diff is quoted.

Offline WAV `ok` checks the demod function only. It does not accept an
ADC driver that is not the table above.

| Own in RIGNEXO | Vendor from OpenTNC (adapt) |
| --- | --- |
| `kiss_cdc`, Mode‑4 USB, PTT/TX AFSK | `biquad.c/h`, float biquad path |
| `board_config.h` pins | `demod.c` **BIQUAD case only** (strip other demods) |
| build / CMake | HDLC RX: `ConsumeSubbit` / NRZI / FCS for the **3** contexts |
| STAT / MODE_LED | Minimal shims replacing Zephyr/`globals`/`leds` |

Suggested tree: `src/opentnc_rx/` (GPL SPDX headers preserved).

## Files to start from (upstream)

| File | Role |
| --- | --- |
| `src/biquad.c`, `src/biquad.h` | Filters |
| `src/fp32.h` | Fixed point (RP2040 path); RP2350 uses float |
| `src/demod.c`, `src/demod.h` | Keep **Init** biquad setup + **BIQUAD** branch of `Demodulate`; stub/remove G3RUH/V26/DPLL/multibaud |
| `src/hdlc.c`, `src/hdlc.h` | RX: `InitHDLC`, `ConsumeSubbit`, FCS OK → frame; strip TX encoder / FX.25 / layer2 calls |
| `src/board.h` constants | Rates above only — do not pull Zephyr types into product headers |

**Do not** copy Zephyr (`k_sem`, `DEVICE_DT_GET`, logging). **Do** copy the
Pico SDK calls in the sampler table above (`adc_set_clkdiv`,
`adc_fifo_setup`, `dma_channel_*`, `adc_run`). “Match semantics” does
**not** mean reuse `afsk_rx_alarm_cb`. Core1 may drain the ready-flag;
it may not invent the sample period.

## Shim requirements (implementer)

Provide thin RIGNEXO shims so vendored files compile:

- `LOG_*` → no‑op or CDC debug  
- LEDs → no‑op or map to MODE_LED hooks  
- `tnc_state.demodulator` → fixed `BIQUAD_FILTER_DEMODULATOR`  
- On good frame: call existing KISS enqueue (same as current DW frame_cb)  
- Replace `ax25buffer` alloc with a fixed RX frame buffer (≥512 B payload) if that simplifies stripping layer2  

## CPU / RAM (tool‑backed)

| Item | Value |
| --- | --- |
| Primary MCU | RP2350‑Zero (FPU) — use **float** path like OpenTNC Pico2 |
| RP2040‑Zero build | **fp32** path (OpenTNC Pico classic) |
| OpenTNC ADC buffer | `CONFIG_ADC_BUFFER_BYTES_LOGARITHM=11` → 2 KiB/set; two sets |
| Author CPU | ≤~20% per demod @125 MHz FP on M0+; 3 demods ⇒ plan ~half core; FPU M33 easier |
| Heap | No OpenTNC `CONFIG_AX25_HEAP_SIZE=34000` stack — KISS‑only |

Realtime gate remains: `fifo_drop≈0` at **38400** into the average×4 path.

## Board pins (unchanged)

`board_config.h`: audio in **GPIO28 / ADC2**; TX/PTT unchanged.

## Verification (no invent‑on‑hardware loop)

1. **Host offline (required before READY):** feed proven  
   `agent-workspaces/tester/live_logs/airrec_20261126_040303.u16`  
   (or WAV) through the **same** 38400→avg4→biquad→HDLC chain (resample
   26400→38400 with documented linear interpolation). Record `ok` / frames.  
   Floor: **ok≥1** on that AF (OpenTNC‑class success on known digi).  
2. **Device acceptance (tester):** Mode 4; STAT shows rx engine = opentnc,
   `adc_fs=38400`; `fifo_drop≈0`; `ok≥1`∨`kiss_ok≥1`.  

Design is frozen to OpenTNC rates/algorithm; tester does not invent a new
demod.

## STAT

Expose at least: `rx=otnc` (or similar), `adc_fs=38400`, `demod_fs=9600`,
`decim=4` (boxcar), `ok`, `bad_fcs`, `kiss_ok`, `fifo_drop`, `fifo_hwm`.

## License

Vendored OpenTNC sources keep GPL‑3.0 SPDX. Root README / Licenses note that
Mode‑4 RX includes OpenTNC‑derived code (AE6EO).
