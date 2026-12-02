# `src/aprs_rx/` — APRS RX rebuild (D54 / plan ladder)

**Track:** `plan_aprs_rp2040_llm.md` via `backlog_aprs_rx_plan.md`.  
**Not** the frozen Mode‑4 Direwolf path (`src/direwolf_afsk/**`).

**How bursts are detected / measured (F1 as-built):**  
[`../../agent-workspaces/implementer/aprs_rx_burst_detection_method.md`](../../agent-workspaces/implementer/aprs_rx_burst_detection_method.md)  
(Goertzel 1200/2200 + noise@400 → `burst_n`; 120 s heard±1; RAM snapshots;  
F1_M1D air PASS 2026-11-24. Pending architect promote to `docs/`.)

## Layout

| Path | Milestone | Role |
| --- | --- | --- |
| `rxplan_m0.*` | STATUS | `RGNX STATUS` … `STATUSEND` |
| `capture/rx_capture.*` | F1 | ADC + STATS + burst ring + `RGNX BURSTS` |
| `capture/tone_burst.*` | F1_M1C | Goertzel 1200/2200/400 + `burst_n` SM |
| `capture/afsk_bits.*` | **BITS1** | Integrate-dump mark/space → raw bits + `RGNX BITS *` |
| `diag/` | F1_M2 | WAV/PCM (deferred) |
| `hdlc/nrzi.*` | **F3_M6** | NRZI + quality scan (host ingest of BITS dumps) |

## Host ASCII (Mode 4)

| Command | Effect |
| --- | --- |
| `RGNX STATUS` | id=`RXPLAN_F1_M1D`, Fs, `burst_n`, `snap_n`/`snap_drop` |
| `RGNX STATS` | tone fields + snap counters → `STATSEND` |
| `RGNX BURSTS` | one snapshot/event → `BURSTSEND` |
| `RGNX BITS ARM` | arm raw bit ring (gate=BURST) |
| `RGNX BITS ARM ALL` | arm without burst gate |
| `RGNX BITS DUMP` | hex raw bits → `BITSEND` |
| `RGNX CLRSTATS` | reset tone SM + burst ring |

**BITS1:** raw `1=mark1200` `0=space2200`; SPB=22 @ 26400. No NRZI yet.

Offline: `./scripts/run_rxplan_bits1_offline.sh` · burst probe: `run_rxplan_m1c_offline.sh`
