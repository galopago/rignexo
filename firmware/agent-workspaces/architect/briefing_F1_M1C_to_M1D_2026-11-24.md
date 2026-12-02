# Architect briefing — improve burst **tests** using F1_M1C tester data

Date: 2026-11-24  
Inputs: `RETURN_F1_M1C_burst_snapshots_ram_20261124.md`,
`live_logs/f1_m1c_stats_20261124_222347.*`

## What the tester proved (keep)

| Gate | Result | Use in next tests |
| --- | --- | --- |
| Tone-bin detector vs M1B | `in_burst` stuck **0/12**; active_blocks ~2.6% | Keep tone path; do not reopen wideband `ac_pp` gate |
| Fs / overruns | ≈26400 / 0 | Keep |
| `burst_n` in 120 s | **4** (series 1→2→3→4 spaced ~30 s in polls) | Compare to **heard count ±1** in **that** window — not ≥10 |
| Instant STATS | Last-block P1200/P2200/… | Useful live, **insufficient** post-facto |

## Gap that blocks better burst testing

After 120 s, tester cannot answer: *for each of the 4 events, what were peak
tone/SNR/duration?* STATS only shows **now** + session counters. Human:
**defer WAV/M2**; add **per-burst RAM snapshots** dumpable on CDC.

## Improved burst-detection **test** procedure (tester + accept language)

Live window remains **120 s**. Digi period is **not** a scoring model.

| Step | Action | Pass criterion |
| --- | --- | --- |
| 1 | `CLRSTATS` (clears counters **and** snapshot ring) | — |
| 2 | 120 s air, squelch open | Human notes **heard_n** (and optional spectrogram marks) |
| 3 | `RGNX STATS` | `burst_n` within **heard_n ± 1**; `in_burst=0` at end; overruns=0 |
| 4 | `RGNX BURSTS` (new) | Dump **burst_n** rows (or fewer only if overflow flagged); each row has index, t, dur, peak tones/SNR |
| 5 | Sanity on rows | Each snapshot: `tone_score` or `snr_like` clearly above idle STATS samples; durations plausible for digi (&lt;~2 s typical) — **observational**, not cadence math |
| 6 | Stuck check | Fraction of mid-window polls with `in_burst=1` ≈ 0 (M1C already PASS) |

**Do not:** require `burst_n≥10`; score decode; reopen F1_M2 WAV as primary.

## Decision / handoff

**D57 / `RXPLAN_F1_M1D`:** implement snapshot ring + `RGNX BURSTS` dump.
F1_M1C remains “detector class OK pending heard±1 CLOSE”; M1D enables durable
per-event records for the improved tests above.
