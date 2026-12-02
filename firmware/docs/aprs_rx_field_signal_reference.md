# APRS RX field signal reference (capture / burst instrumentation)

**Audience:** architect, implementer, tester — future demod work.  
**Status:** living reference from RXPLAN F1 measurement track (2026-11-24).  
**Not product CLOSE:** these numbers characterize **incoming AF on GPIO28**
under one bench; they are **not** a frozen decode target
([`fixture_not_product_truth.md`](fixture_not_product_truth.md)).

Related: `plan_aprs_rp2040_llm.md`, `agent-workspaces/architect/backlog_aprs_rx_plan.md`,
D54–D60.

**Product focus (D60):** the hard problem is recovering a **raw channel bit
stream** from this AF. NRZI/HDLC/FCS come after bits are dumpable.

---

## 1. Field conditions (how the signal arrives)

| Condition | Practice on this bench |
| --- | --- |
| Radio B squelch | **Always open** → continuous hiss / noise floor, not true silence |
| AF path | Radio audio → existing conditioning → **GPIO28 / ADC2** |
| Digi / TX A | APRS-class bursts; period often ~30 s (**context only** — not a scoring model) |
| Burst length | Often **~1.0–1.2 s** in measured M1D snaps (can be &lt;1 s) |
| Live test window | **120 s** (human rule) |
| Product mode for F1 | Mode 4 rebuild capture (`src/aprs_rx/capture/`), DW RX **idle** |

Do **not** design gates that assume “N bursts = window/30”. Score events that
**occur in the window** (heard / spectrogram / device `burst_n`).

---

## 2. Capture configuration (methods)

| Parameter | Value | Notes |
| --- | --- | --- |
| Configured Fs | **26400 Hz** | Plan F1 (22 samples/symbol @ 1200) |
| Measured Fs | **≈26386…26400 Hz** | `fs_hz_meas` from sample counter vs time |
| Block | **264 samples ≈ 10 ms** | Stats / Goertzel per block |
| Overruns | **0** in F1 air sessions cited below | Gate: keep ≈0 |
| ADC midscale | **mean ≈ 2037–2040** (12-bit) | DC monitor only |
| Open-squelch wideband | `ac_pp` often **~150–250** on idle STATS polls | **Not** the activity gate |

Commands (Mode 4 CDC ASCII):

| Command | Role |
| --- | --- |
| `RGNX CLRSTATS` | Clear counters + burst snapshot ring |
| `RGNX STATUS` / `RGNX STATS` | Instant + session metrics (`…END` / `STATSEND`) |
| `RGNX BURSTS` | Per-event RAM snapshots (`BURSTSEND`) |

---

## 3. Measurement methods — what failed vs what works

### 3.1 Failed / non-discriminating (do not revive as gate)

| Method | Why it fails here | Evidence |
| --- | --- | --- |
| Poll `last` block every ~5–10 s | Sparse digi missed between polls | F1_M1 metric gap return |
| DC-inclusive RMS (~2038) | Dominated by DC; hides AC digi | Same; code comment |
| Session `peak` alone | Proves **some** AF once; does not count bursts | peak span 1450 while `last` tiny |
| Wideband `ac_pp` + collapsing EMA baseline | Open-squelch hiss pulls thr under floor → `in_burst` sticky | F1_M1B: baseline ~210→34; sticky |

Artifacts:  
`agent-workspaces/tester/returns/RETURN_F1_M1_metric_gap_20261124.md`  
`agent-workspaces/tester/returns/RETURN_F1_M1B_no_cadence_model_20261124.md`  
`live_logs/f1_m1_stats_20261124_213708.*`  
`live_logs/f1_m1b_stats_20261124_220622.*`

### 3.2 Working class (spectrogram-aligned)

| Method | Definition |
| --- | --- |
| Tone bins | Per-block power near **1200 Hz** and **2200 Hz** (Goertzel/DFT class) |
| Noise bin | Off-APRS bin (**~400 Hz** in F1_M1C/D) |
| Score | `tone_score ≈ P1200 + P2200`; `snr_like = tone_score / Pnoise` |
| Burst SM | Enter/exit hysteresis on tone score vs frozen floor; commit snapshot on **burst end** |
| Gate | `burst_n` vs **heard_n ± 1** in 120 s; `in_burst` not stuck; overruns≈0 |
| Per-event record | RAM ring + `RGNX BURSTS` (D57) — **prefer over WAV** for this stage |

Artifacts:  
`live_logs/f1_m1c_stats_20261124_222347.*`  
`live_logs/f1_m1d_stats_20261124_223742.*`  
`returns/RETURN_F1_M1C_burst_snapshots_ram_20261124.md`

---

## 4. Reference values — open squelch (idle polls)

Illustrative **between-burst** STATS samples (not frozen thresholds):

| Quantity | Typical order (idle polls) |
| --- | --- |
| `mean` (DC) | ~2038–2040 |
| `ac_pp` (diag) | ~150–250 |
| Instant `tone_score` | often **≪** in-burst peaks; can be 1e5…1e6 class or lower |
| Instant `snr_like` | often **&lt; 1** (noise-dominated) when idle |

Wideband session peak during digi activity (F1_M1): raw min/max span up to
**~1450** counts — proves AF reached ADC2 even when `last` looked quiet.

---

## 5. Reference values — digi bursts (F1_M1D, 2026-11-24)

**Session:** Mode 4, RP2350, 120 s after `CLRSTATS`, squelch open.  
**Result:** `burst_n=4`, `snap_n=4`, `snap_drop=0`, human **heard** those
bursts (PASS heard±1). `fs_hz_meas≈26400`, `adc_overruns=0`, `in_burst` not
stuck.

**Log:** `agent-workspaces/tester/live_logs/f1_m1d_stats_20261124_223742.log`

| idx | t0_ms | dur_ms | peak_P1200 | peak_P2200 | peak_Pnoise | peak_tone | peak_snr | mean_tone | mean_dc | peak_ac_pp |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | 44852 | **1170** | 4.72e7 | 2.84e7 | 1.50e6 | 5.18e7 | 5425 | 2.14e7 | 2039 | 226 |
| 2 | 74532 | **1190** | 7.33e7 | 2.49e7 | 2.17e6 | 8.59e7 | 50215 | 3.29e7 | 2039 | 253 |
| 3 | 105252 | **1170** | 4.76e7 | 2.20e7 | 1.73e6 | 5.24e7 | 25681 | 2.00e7 | 2039 | 227 |
| 4 | 135362 | **1160** | 5.01e7 | 2.31e7 | 2.02e6 | 5.53e7 | 190087 | 3.03e7 | 2039 | 221 |

**Δt between starts (ms):** 29680, 30720, 30110 — ~30 s spacing **observed**,
not used as a gate.

**How to read this for future DSP:**

- In-burst **peak tone** is typically **~1e7–1e8** class vs idle much lower.  
- **P1200** often dominates **P2200** at peaks in this capture (not a universal
  law — mark/space energy varies).  
- **peak_ac_pp ~220–250** during bursts can look similar to idle wideband pp —
  another reason wideband pp is a bad detector.  
- Duration ~**1.16–1.19 s** for these four events.

---

## 6. Standard test procedure (reproduce)

```text
# Build/flash Mode 4 UF2 (rebuild capture path)
RGNX CLRSTATS
# Live 120 s — squelch OPEN; note heard_n (ear and/or spectrogram)
RGNX STATS    # burst_n, fs_hz_meas, overruns, in_burst
RGNX BURSTS   # one snapshot per burst_n (check snap_drop)
```

**PASS (instrument):**  
`burst_n ∈ heard_n ± 1`, `snap_n` matches (minus documented drops),
`adc_overruns≈0`, `fs_hz_meas≈26400`, `in_burst=0` at end, `BURSTSEND` seen.

**Do not score:** `kiss_ok` / decode on this procedure alone.

Save logs under `agent-workspaces/tester/live_logs/` and a one-page return
under `agent-workspaces/tester/returns/` or `test_runs.md`.

---

## 7. Artifact index (canonical paths)

| ID | Role | Path |
| --- | --- | --- |
| F1_M1 | Fs/overrun; bad RF metric lesson | `live_logs/f1_m1_stats_20261124_213708.*` |
| F1_M1 gap | Methodology | `returns/RETURN_F1_M1_metric_gap_20261124.md` |
| F1_M1B | Wideband fail | `live_logs/f1_m1b_stats_20261124_220622.*` |
| F1_M1B return | Cadence ban | `returns/RETURN_F1_M1B_no_cadence_model_20261124.md` |
| F1_M1C | Tone detector OK class | `live_logs/f1_m1c_stats_20261124_222347.*` |
| F1_M1C ask | Snapshots &gt; WAV | `returns/RETURN_F1_M1C_burst_snapshots_ram_20261124.md` |
| F1_M1D | **Reference burst table** | `live_logs/f1_m1d_stats_20261124_223742.*` |

Architect notes:  
`agent-workspaces/architect/note_F1_M1_open_squelch_bursts_2026-11-24.md`  
`agent-workspaces/architect/note_F1_burst_vs_spectrogram_2026-11-24.md`  
`agent-workspaces/architect/briefing_F1_M1C_to_M1D_2026-11-24.md`

---

## 8. Update policy

When a new 120 s session produces materially different burst levels or
durations, append a dated subsection here and link the new log — do **not**
delete prior rows (they document variability). Never replace adaptive demod
design with “match only the 2026-11-24 table.”
