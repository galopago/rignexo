# APRS RX F1 — Burst detection & measurement method (as-built)

**Status:** Working record from the D54 rebuild ladder (F1_M1 → F1_M1D).  
**Audience:** Future implementer / architect / tester who need to know *how*
bursts were detected and scored before any demod existed.  
**Promote to:** `docs/` (architect) when normative — see pending below.  
**Language:** English (firmware methodology convention).

---

## 1. Why this exists

Live Mode-4 APRS decode failed for a long stretch. Decision **D54** stopped
fine-tuning Direwolf and restarted RX as an instrumented ladder. Through F1,
**success means observing and counting AF digi bursts**, not decoding AX.25.

This note freezes:

1. The **physics feature** that finally matched ear/spectrogram.  
2. The **state machine** that turns that feature into `burst_n`.  
3. The **measurement procedure** (120 s window, heard±1, RAM snapshots).  
4. **Measured** air numbers from the first closed snapshot run (F1_M1D PASS).

Fixtures (Mode1 WAVs) are **probes** (D51) — not product CLOSE truth.

---

## 2. Evolution (what failed, what stuck)

| ID | Method | Outcome |
| --- | --- | --- |
| F1_M1 | Block min/max + **DC-inclusive** RMS; poll `last` | Fs/overrun PASS; RF gate **unscorable** (sparse digi vs 5 s poll) |
| F1_M1B | Wideband `ac_pp` + EMA baseline + `burst_n` | AF present (`max_ac_pp` high) but baseline **collapsed** under open squelch → sticky `in_burst` |
| F1_M1C | **Goertzel tone bins** 1200/2200 + noise@400 → `burst_n` | Sticky fixed; air `burst_n=4` / 120 s |
| F1_M1D | Same detector + **16-slot RAM snapshot** per burst + `RGNX BURSTS` | **PASS** — `burst_n=4` = heard; 4 snapshots; `snap_drop=0` |

**Lesson:** Open squelch is continuous **wideband hiss**. Digi is short energy
**concentrated near 1200/2200 Hz**. Ear and spectrogram are frequency-selective;
raw peak-to-peak is not.

---

## 3. Capture front-end (shared)

| Item | Value |
| --- | --- |
| Path | `src/aprs_rx/capture/rx_capture.*` |
| Pin | GPIO **28** = ADC2 (`board_config`) |
| Fs cfg | **26400** Hz (22 samples/symbol @ 1200) |
| Fs truth | Always print **`fs_hz_meas`** = samples×1000/ms since CLR; never claim cfg alone |
| Block | **264** samples ≈ **10 ms**; double-buffer; overrun = drop when READY not drained |
| DW RX | Idle during rebuild (no 24 kHz demod timer / no core1) |
| TX | Capture paused around AFSK TX |

---

## 4. Detection method (F1_M1C / M1D — current)

**Code:** `src/aprs_rx/capture/tone_burst.c` (portable; same path as offline harness).

### 4.1 Per-block feature (≈10 ms)

1. Remove block mean (AC couple).  
2. **Goertzel** power at:
   - **1200 Hz** → `P1200` (mark)
   - **2200 Hz** → `P2200` (space)
   - **400 Hz** → `Pnoise` (off-APRS reference)
3. `tone_score = P1200 + P2200` (documented choice).  
4. `snr_like = tone_score / max(Pnoise, ε)`.

Wideband `ac_pp` / DC RMS remain **diagnostic only** — **not** the activity gate.

### 4.2 Open-squelch floor (not “silence”)

Field reality: squelch **always open**; digi ~30 s; bursts often **&lt;1 s**.

| Step | Rule |
| --- | --- |
| Bootstrap | First **64** blocks (~640 ms) after `CLRSTATS` → mean `tone_score` = baseline |
| Idle update | Slow EMA: up `/32`, **down `/256`** (prevents M1B collapse) |
| In burst | **Freeze** floor |
| Enter thr | `baseline × 2.5` and `snr_like ≥ 1.8` |
| Exit thr | `baseline × 1.3` or `snr_like < 1.2` |

### 4.3 Burst state machine → `burst_n`

| Event | Condition |
| --- | --- |
| Enter | Enter conditions true for ≥ **3** consecutive blocks (~30 ms) |
| Count | **`burst_n++` once** on that idle→active edge |
| Exit | Exit conditions true for ≥ **15** blocks (~150 ms) → one digi ≈ one count |
| Sticky ban | Mid-window polls should show `in_burst=0` almost always |

**Scoring ban:** digi cadence arithmetic (“≥10 because 30 s”) is **not** a gate.  
Live window = **120 s**; compare `burst_n` to **heard / spectrogram events in that window (±1)**.

### 4.4 Offline proof (probe)

```text
./scripts/run_rxplan_m1c_offline.sh
WAV: mode1_adc_capture_20261122_192633.wav
known_bursts=6 → burst_n=6 delta=0 gate=PASS
```

(D51: probe only.)

---

## 5. Per-burst measurement records (F1_M1D)

On each burst **end**, one RAM slot is written (ring depth **16**).

| Field | Meaning |
| --- | --- |
| `idx` | **1-based** since `CLRSTATS` (= `burst_n` at accept) |
| `t0_ms` / `t1_ms` | Boot time at enter / exit |
| `dur_ms` / `dur_blocks` | Duration |
| `peak_P1200/2200/Pnoise` | Peak Goertzel powers while active |
| `peak_tone` / `peak_snr` | Peak score / SNR-like |
| `mean_tone` / `mean_dc` | Means over active blocks (exit hysteresis quiet skipped) |
| `peak_ac_pp` | Diagnostic only |
| Overflow | Overwrite oldest; `burst_snap_drop++` |

**Host:** `RGNX BURSTS` → ASCII rows → `BURSTSEND`.  
`CLRSTATS` clears counters **and** the ring.

---

## 6. Host ASCII (Mode 4 KISS CDC)

| Command | Purpose |
| --- | --- |
| `RGNX STATUS` | id, uptime, pins, Fs, `burst_n`, `snap_n`/`snap_drop` |
| `RGNX STATS` | Live tone + baseline/thr + snap counters → `STATSEND` |
| `RGNX BURSTS` | Per-event snapshots → `BURSTSEND` |
| `RGNX CLRSTATS` | Reset measure window, SM, ring |

Build id at M1D close: **`RXPLAN_F1_M1D`**.

---

## 7. Fact (measured) — F1_M1D air PASS (2026-11-24)

**Log:** `agent-workspaces/tester/live_logs/f1_m1d_stats_20261124_223742.log`  
**Summary:** `…_223742_summary.txt`  
**Tester handoff:** CLOSED PASS (heard±1; no `kiss_ok`; WAV deferred).

| Gate | Number |
| --- | --- |
| `id` | `RXPLAN_F1_M1D` |
| `fs_hz_meas` | 26399…26400 |
| `adc_overruns` | **0** |
| `in_burst` stuck | **0** (stuck_frac=0) |
| Window | **~120 s** after CLRSTATS |
| `burst_n` | **4** |
| Human heard | those bursts (**±1 PASS**) |
| `snap_n` / `snap_drop` | **4** / **0** |
| Poll series | `[1,1,1, 2,2,2, 3,3,3, 4,4,4]` (~30 s spacing in polls) |

### Snapshots (how the four bursts “arrived”)

| idx | t0_ms | t1_ms | dur_ms | peak_tone | peak_snr | mean_dc | peak_ac_pp |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 44852 | 46022 | **1170** | 5.18e7 | 5425 | 2039 | 226 |
| 2 | 74532 | 75722 | **1190** | 8.59e7 | 50215 | 2039 | 253 |
| 3 | 105252 | 106422 | **1170** | 5.24e7 | 25681 | 2039 | 227 |
| 4 | 135362 | 136522 | **1160** | 5.53e7 | 190087 | 2039 | 221 |

**Observations (fact, not decode claims):**

- Each event lasts **~1.16–1.19 s** (plausible digi length).  
- Spacing of starts ≈ **30 s** (44852 → 74532 → 105252 → 135362).  
- Peak tone/SNR during events ≫ idle STATS samples (idle `snr_like` often &lt;1–3).  
- `mean_dc` ≈ **2039** (open-squelch bias); gate was **tone**, not DC.

---

## 8. Recommended regression procedure (keep)

```text
Mode 4, squelch OPEN
RGNX CLRSTATS
# exactly 120 s; human notes heard_n (optional spectrogram marks)
RGNX STATS   → burst_n ∈ heard_n±1; in_burst=0; overruns=0; fs≈26400
RGNX BURSTS  → snap_n ≈ burst_n; snap_drop=0 (or explained)
# Spot-check: each idx peak_tone/peak_snr elevated vs idle
# Do NOT score kiss_ok; do NOT use cadence math; WAV not required for this gate
```

---

## 9. Non-goals at this layer

- Bit sync / NRZI / HDLC / FCS / KISS RX success  
- Direwolf Profile A live “cure”  
- Product WAV dump (F1_M2 deferred by human at M1D)  
- Absolute volume thresholds as the primary gate  

Next ladder steps after durable burst observability: corpus/oracle (F2) or
WAV export (F1_M2) when released — still without skipping measurement rules
(D43 / D49 / D51).

---

## 10. Source map

| Piece | Path |
| --- | --- |
| Capture + ring | `src/aprs_rx/capture/rx_capture.[ch]` |
| Tone + SM | `src/aprs_rx/capture/tone_burst.[ch]` |
| STATUS | `src/aprs_rx/rxplan_m0.[ch]` |
| ASCII | `src/kiss_cdc.c` (`STATUS`/`STATS`/`BURSTS`/`CLRSTATS`) |
| Offline | `tools/rxplan_m1c_offline.c`, `scripts/run_rxplan_m1c_offline.sh` |
| Plan | `plan_aprs_rp2040_llm.md`; backlog `agent-workspaces/architect/backlog_aprs_rx_plan.md` |
| Decisions | D54 rebuild; D55 wideband (fail); D56 tone; D57 snapshots |

---

## Pending (architect)

Promote this file (or an edited subset) to e.g.
`docs/aprs_rx_burst_instrumentation.md` and link from
`docs/architecture.md` / `aprs_tnc_mode_architecture.md` so the method is
normative project documentation, not only an implementer note.
