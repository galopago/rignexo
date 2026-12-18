# Implementer notes

## D87.1 hygiene — 2026-12-18

Removed `COMPILE_OPTIONS "-O3"` from the Mode-4 sources in `CMakeLists.txt`.
`CONFIG_FPU=1` and the include directories stay. Tester re-check (no flash):
Mode-4 compile lines still `-Os`, `-O3` count 0 on rp2350 and rp2040.

## M4_PICO_NATIVE1 (D87) — 2026-12-01

Mode 4 device path is `src/mode4_tnc/` (pico-native verbatim + D-1/D-1b/D-2).
STAT counters to compare are `#dbg` fields `ov`, `half`, `dec` (flat/highboost/highcut) and a CDC KISS frame count. No device number from this desk.

## OTNC_KISS1 (D83)

## Vendored / adapted (GPL-3.0)

| File | Role |
| --- | --- |
| `src/opentnc_rx/biquad.c/h` | From OpenTNC (float + fp32) |
| `src/opentnc_rx/fp32.h` | From OpenTNC |
| `src/opentnc_rx/otnc_demod.c/h` | Demod-4 BIQUAD ×3 EQ only |
| `src/opentnc_rx/otnc_hdlc.c/h` | ConsumeSubbit / FCS / Flag → KISS cb |
| `src/opentnc_rx/otnc_rx.c/h` | avg×4 + ADC glue |
| `src/opentnc_rx/LICENSE.opentnc` | Attribution |

## Device Mode-4 (D85 sampler)

- `BOARD_AFSK_RX_SAMPLE_RATE_HZ=38400`
- `adc_set_clkdiv(1249)`, FIFO DREQ, DMA 1024×int16 ×2, ring 11, chain
- core1: `otnc_adc_service` → `otnc_rx_handle_block(1024)` → one `otnc_demodulate(256)`
- STAT: `Lotnc … clkdiv=1249 dma_overrun=`
- `otnc_rx_process_adc12` remains for the host tool only (64-sample batches)
- Direwolf **not linked** in device binary (sources remain for host tools)
- No live `ok` from this change. Tester builds and flashes.

## OTNC_INJECT1

- Command `RGNX OTNC INJECT 9216000` then 9216000 raw LE int16 bytes
- Each 2048 B → `s_set0` → `otnc_rx_handle_block(1024)`
- END reports HDLC `ok` / `bad_fcs` / `bits` / `samples=4608000`
- Host dump: `otnc_s1_offline --dump-int16` (bytes before in-place avg)
- Gate: device `ok=3` next to host 1932 / 131634. Not claimed from this desk.

## Offline numbers (host)

```text
WA8LMF T03 flat: ok=100 frames_cb=100  PASS
WA8LMF T02 deemph: ok=927 PASS
AIRREC 20261126_040303.u16: ok=0 bad_fcs≈1794  FAIL (floor)
```

Command:

```bash
./scripts/run_otnc_s1_offline.sh agent-workspaces/tester/fixtures/wa8lmf_tnc_test/tracks/wav/03_100_mice_flat.wav
./scripts/run_otnc_s1_offline.sh agent-workspaces/tester/live_logs/airrec_20261126_040303.u16
```

## Tester

```bash
./scripts/build.sh
./scripts/flash.sh
# Mode 4: RGNX STAT → rx=otnc adc_fs=38400; gate fifo≈0 ∧ (ok≥1∨kiss_ok≥1)
```
