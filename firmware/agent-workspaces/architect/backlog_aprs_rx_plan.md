# Backlog — APRS RX **rebuild from zero** (plan_aprs)

**Source plan:** `plan_aprs_rp2040_llm.md` (authoritative ladder)  
**Decision:** **D54** — stop fine-tuning the non-working Direwolf Mode-4 RX
path. Build the RX stack **again**, micro-milestone by micro-milestone.  
**Keep:** USB modes, TX/KISS/LED, board pin map, Mode 1 FT8 audio path as
**driver reference only**.  
**Do not:** patch `dw_afsk` / Profile A for “one more cure”; BITCAP2 and DEC1
are **withdrawn** as product lines.

**Platform note:** Product board is **RP2350-Zero** (RP2040-Zero same pins).
Plan text says RP2040 — apply the same ladder; measure cycles/RAM on the
chip you flash.

**Protocol:** Human releases one ID → architect handoff → *act as
implementer* → tester verifies → next only on human gate.

**D66 (binding):** Never A/B or gate a discriminator using bit dumps from
another discr — re-demod AF or take a **new** air dump from the path under
test. See `docs/same_discriminator_bits_hard_rule.md`.

---

## Withdrawn (old “fix the broken demod” track)

| ID | Status |
| --- | --- |
| BITCAP2, LIVE1/FS1 decode cures, DEC1-as-cure | **WITHDRAWN** as product work |
| Direwolf Profile A live RX | **Frozen** — not the rebuild target; may remain in tree unused by new path |

---

## Ladder (strict order)

| # | ID | Plan | Implementer | Tester | Accept |
| --- | --- | --- | --- | --- | --- |
| 1 | `RXPLAN_F0_M0` | F0+M0 | Inventory hooks in firmware notes + M0 diag (version/uptime/ADC state/counters); **no DSP** | Confirm radios / truth method; 30 min stability if flashed | **DONE** M0 PASS (soak waived) |
| 2 | `RXPLAN_F1_M1` | F1/M1 | Capture + Fs/overrun | — | **PARTIAL** (Fs PASS; RF gate blocked) |
| 2b | `RXPLAN_F1_M1B` | F1/M1 amend | Wideband AC + burst_n | — | **FAIL class** (baseline collapse) |
| 2c | `RXPLAN_F1_M1C` | M1/M3-lite | Tone-bin burst_n | 120 s air burst_n=4; sticky fixed | **MEASURED** (heard±1 CLOSE open) |
| 2d | `RXPLAN_F1_M1D` | obs | Per-burst RAM snapshots + `RGNX BURSTS` (D57); defer WAV | 120 s dump = 1 row/event | **DONE PASS** |
| 3 | `RXPLAN_F1_M2` | F1/M2 | PCM/WAV export | — | **SUPERSEDED** by AIRREC1 (D71) |
| 4 | `RXPLAN_F2_WA8LMF1` | F2 | WA8LMF corpus harness (D68) | T03=100/100; bar=YES | **DONE PASS** |
| 4b | `RXPLAN_RX_LIVE1` | F5 | Stream decode on device (D69) | air ok=0 kiss=0 | **FAIL transfer** |
| 4c | `RXPLAN_INJ1` | — | Wire inject | — | **WITHDRAWN** (human) |
| 4d | `RXPLAN_AIRREC1` | F1/M2 | Air ADC grabador (D71) | END stuck; no file | **FAIL transport** |
| 4d2 | `RXPLAN_AIRREC1B` | F1/M2 | ADC grabador structured (D72) | PASS ov=0 drop=0; DW 4/4 | **DONE PASS** |
| 4d3 | `RXPLAN_AIRREC_OFF1` | F5 | Re-demod `.u16` (D73) | ok=0 ≈ LIVE1 | **FAIL (our demod)** |
| 4d4 | `RXPLAN_DEMOD_AIR1` | M4 | CORR levers on AIRREC | ok still 0 | **FAIL class** |
| 4d5 | `RXPLAN_DW_AIR1` | F5 | DW Profile A on air (D75) | offline ok=4; air fifo_drop | **FAIL realtime** |
| 4d6 | `RXPLAN_DW_RT1` | — | “Try harder drain” | — | **WITHDRAWN** (D76.1) |
| 4d7 | `RXPLAN_DW_RT_MEAS1` | — | Pico CYCCNT tool | — | **WITHDRAWN** (D76.2) |
| 4d8 | `RXPLAN_DW_DEC2` | D45/D77 | Decimate×2 Profile A | fifo PASS; air ok=0 | **PARTIAL** (RT PASS / decode FAIL) |
| 4d9 | `RXPLAN_DW_XFER1` | — | “Re-prove digi arrived” | — | **WITHDRAWN** (D79.1 AF CLOSED) |
| 4d10 | `RXPLAN_DW_PATH1` | — | Phase fix as air cure | — | **WITHDRAWN** |
| 4d11 | `RXPLAN_DW_SAME1` | — | Hardware same-sample tap | — | **WITHDRAWN** (D80.1) |
| 4d12 | `RXPLAN_DW_PRE105` | — | 24k pre=105 as air cure | — | **WITHDRAWN** (D82 not 100% air) |
| 4e | `RXPLAN_AIRGAP1` | F7 | Live harden only after offline ok≥1 | air ok≥1 | **QUEUED** |
| 5a | `RXPLAN_BITS1` | M4+M5 | ADC → raw bits + dump | air bits_n=5616 / 4 bursts | **DONE PASS** |
| 5 | `RXPLAN_F3_M6` | F3/M6 | NRZI + real dump metrics | decoder_grade=YES | **DONE PASS** |
| 6 | `RXPLAN_F3_M7` | F3/M7 | HDLC flags alone | — | **SKIPPED** (covered by M6) |
| 7–8 | `RXPLAN_F3_FRAME1` | M8+M9 | Destuff + FCS on air bit dump | air ok=0 → NO | **DONE (NO)** |
| 5b | `RXPLAN_BITS2` | M4+M5↑ | PLL sync (D63) | air ok=0; abort/slip↓ | **PARTIAL** (sync↑ frame NO) |
| 5c | `RXPLAN_BITS3` | M4↑ | Goertzel soft (D64) | air ok=0; soft “confident” | **FAIL** (falsified) |
| 5d | `RXPLAN_BITS4` | M4 | CORR default (D65) | air ok=0 ≈ BITS2/3 | **FAIL** (falsified) |
| 5e | `RXPLAN_AFDUMP1` | F1/M2 | Air PCM export | — | **WITHDRAWN** (D67 amend; not one-dump product) |
| 5f | polarity A/B | host | FRAME1 `--invert` on **BITS4 dump only** | ok A vs B | **TESTER** (no code) |
| 9 | `RXPLAN_M3` | M3 | Spectral probe only (not squelch) | Burst vs silence | Separation numbers |
| 10 | `RXPLAN_M4` | M4 | Discriminator + soft traces | Synth+WAV | Traces; no abs volume thr |
| 11 | `RXPLAN_M5` | M5 | Clock recovery isolated | Phase offsets | Symbols OK |
| 12 | `RXPLAN_F4` | F4 | PC reference chain | Corpus + fail traces | First frontier named |
| 13 | `RXPLAN_F5` | F5 | Port + PC↔MCU equate | Same WAV both sides | No overrun; margin |
| 14 | `RXPLAN_F6` | F6 | Live RF taxonomy | ≥100 verified emissions | Rates + causes |
| 15 | `RXPLAN_F7` | F7 | One-var robustness | A/B series | Improve or revert |
| 16 | `RXPLAN_F8` | F8 | Soak + KISS/diag | ≥4 h class | Repro procedure |

**M3 note (plan):** exploratory only; final demod stays **always on** — never
sync RX to the 30 s beacon.

---

## Human gate log

| When | Event |
| --- | --- |
| 2026-11-24 | D54: rebuild from zero; BITCAP2 withdrawn |
| 2026-11-24 | **RELEASED** `RXPLAN_F0_M0` |
| 2026-11-24 | F0_M0 M0 **PASS** (tester); soak waived |
| 2026-11-24 | **RELEASED** `RXPLAN_F1_M1` |
| 2026-11-24 | F1_M1 PARTIAL — metric gap (open squelch / sparse digi) |
| 2026-11-24 | **RELEASED** `RXPLAN_F1_M1B` (D55 burst_n) |
| 2026-11-24 | F1_M1B PARTIAL — baseline collapse / sticky in_burst |
| 2026-11-24 | **RELEASED** `RXPLAN_F1_M1C` (D56 tone-bin / spectrogram class) |
| 2026-11-24 | M1C air: burst_n=4; sticky PASS; snapshot request |
| 2026-11-24 | **RELEASED** `RXPLAN_F1_M1D` (D57 per-burst RAM dump) |
| 2026-11-24 | F1_M1D **PASS** (burst_n=4 = heard; 4 snapshots) |
| 2026-11-24 | D58 field signal reference doc published |
| 2026-11-24 | F1_M2 deferred; RELEASED F3_M6 (NRZI) |
| 2026-11-24 | **D60** focus=bits; **RELEASED** `RXPLAN_BITS1` |
| 2026-11-24 | BITS1 air instrument **PASS** |
| 2026-11-24 | **D61 RELEASED** `RXPLAN_F3_M6` (NRZI + real dump check) |
| 2026-11-25 | F3_M6 tester host **PASS** |
| 2026-11-25 | **D62 RELEASED** `RXPLAN_F3_FRAME1` (destuff+FCS on BITS1 dump) |
| 2026-11-25 | FRAME1: frames_from_air_dump=**NO** (ok=0 bad_fcs=1 abort=86) |
| 2026-11-25 | **D63 RELEASED** `RXPLAN_BITS2` (improve bit sync/discr) |
| 2026-11-25 | BITS2 air: instrument PASS; frame **NO** (ok=0 bad_fcs=4 abort=45 slip=8) |
| 2026-11-25 | **D64 RELEASED** `RXPLAN_BITS3` (discriminator/soft; keep PLL) |
| 2026-11-25 | BITS3 air: instrument PASS; frame **NO** (ok=0; soft snr≈23; abort/slip=BITS2) |
| 2026-11-25 | **D65 RELEASED** `RXPLAN_BITS4` (delay discr / correlator; stop Goertzel-soft stack) |
| 2026-11-25 | **D66** same-discriminator bits hard rule (no foreign bit dumps) |
| 2026-11-25 | BITS4 CORR air: frame **NO** (ok=0 bad_fcs=3 abort=43 slip=9) |
| 2026-11-25 | **D67** measure not BITS5; AFDUMP1 **WITHDRAWN** (agnostic demod / D51) |
| 2026-11-25 | Implementer: **no** pending construction; tester polarity A/B on BITS4 |
| 2026-11-25 | Tester WA8LMF bank mirrored (`fixtures/wa8lmf_tnc_test/`) |
| 2026-11-25 | **D68 RELEASED** `RXPLAN_F2_WA8LMF1` (corpus offline before air) |
| 2026-11-25 | F2_WA8LMF1 tester **PASS** (T03=100/100; preair_bar=YES) |
| 2026-11-25 | **D69 RELEASED** `RXPLAN_RX_LIVE1` (live decoder; corpus regression hard) |
| 2026-11-25 | RX_LIVE1 air **FAIL** (ok=0 kiss=0 bad_fcs=27 abort=4626 bits↑) |
| 2026-11-25 | **D70** corpus≠air; decoder robustness FAIL (not “fix radio”) |
| 2026-11-25 | Tester request AIRREC; **INJ1 WITHDRAWN** |
| 2026-11-25 | **D71 RELEASED** `RXPLAN_AIRREC1` (ADC grabador; instrument only) |
| 2026-11-25 | AIRREC1 soak **FAIL** (END truncated loop; samples=3.168e6) |
| 2026-11-25 | **D72 RELEASED** `RXPLAN_AIRREC1B` (resumable banners; plan fix) |
| 2026-11-25 | AIRREC1B **PASS** + DW **4/4** on air WAV/u16 — front-end excuses CLOSED |
| 2026-11-25 | **D73 RELEASED** `RXPLAN_AIRREC_OFF1` (re-demod raw `.u16` on our path) |
| 2026-11-25 | OFF1 **FAIL** ok=0 abort≈4615 on `.u16` (DW 4/4) |
| 2026-11-25 | **D74 RELEASED** `RXPLAN_DEMOD_AIR1` (fix our demod on AIRREC AF) |
| 2026-11-25 | DEMOD_AIR1 PARTIAL: all CORR levers ok=0; WA8LMF still 100/100 |
| 2026-11-25 | Architect bench: `dw_afsk_s1` on AIRREC WAV **ok=2** → **D75 DW_AIR1** |
| 2026-11-25 | DW_AIR1 offline **ok=4** (wav+u16); continuous feed fixed |
| 2026-11-26 | DW_AIR1 air **FAIL** fifo_drop=215756 hwm=2047 ok=0 → D76 |
| 2026-11-26 | Budget from log: drain≈22845/s drop≈1760/s; RT2 had drop=0 |
| 2026-11-26 | **D76.1** withdraw DW_RT1; **D76.2** withdraw Pico MEAS1 |
| 2026-11-26 | Implementer MEAS1 estimate (43.77 µs) merged into evidence |
| 2026-11-26 | Static budget + host D2 ok=1 → **RELEASED** `DW_DEC2` (D77) |
| 2026-11-26 | **D78** Pico budget hard rule (creative non-catastrophic levers) |
| 2026-11-26 | DEC2 air: fifo PASS decode FAIL → **D79** |
| 2026-11-26 | **D79.1** AF arrival CLOSED; withdraw XFER1 empty-air |
| 2026-11-26 | Phase×catchup can kill ok — mechanism only |
| 2026-11-26 | Live catchup Δ≈3 → **WITHDRAW PATH1 cure** |
| 2026-11-26 | Human: no more HW experiments → **WITHDRAW SAME1** |
| 2026-11-26 | Offline PRE105 numbers recorded — **not** air cure |
| 2026-11-26 | **D82** 100% rule → **WITHDRAW PRE105**; implementer BLOCKED |
