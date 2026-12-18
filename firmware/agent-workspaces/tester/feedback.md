# Tester feedback — `rignexo/firmware`

## 2026-12-18 12:07 — Human: LED change notable; no instrument/camera

Human: naked-eye Mode LED during the 12-frame cable decode was NOTABLE
vs Mode 4 idle; cannot measure ms (no instrument, no slow-mo camera).
Observation. Numeric G5 remains BLOCKED on timing evidence. Architect
owns any G5 criteria change.

## 2026-12-18 12:05 — Human: Mode LED changed with the cable frames

Human: "Tambien pude comprobar que el parpadeo del led cambio con esas
tramas". Observation only. Cable retest had 12 KISS and `dec` 12/0/0.
No `led_off_ms` in D87 `#dbg`; no camera timestamps. G5 timings
(150/150 idle, 250/50 after FCS, 3000 ms hold) remain unmeasured.

## 2026-12-18 11:59 — Human: retest cable bench

Human: "prueba nuevamente a ver". Recapture same T03 40 s clip:
idle peak 2; play peak max 22; 12 KISS; dec 12/0/0. Prior 11:51 FAIL
on the same WAV was peak 1–2 / KISS 0.

## 2026-12-18 11:52 — Human: straight cable, jack pins differ

Human: "no puedo usar un cable derecho, pues los pines de entrada y
salida son diferentes!" Observation. Aligns with as-built silkscreen
(SPK 2.5 mm vs MIC 3.5 mm, different T/R/S). Does not by itself prove
that the prior Mode 4 idle `peak` 1–2 was caused by that cable.

## 2026-12-18 11:49 — Human hears Mode 1 AFSK cable TX

Human: "las alcanzo a escuchar". Observation. Mode 4 16 s capture
during that playback: peak=2, KISS 0.

## 2026-12-18 11:31 — Human: radio and frames already tested

Human: "Lo del radio y las tramas ya lo probe". Observation only. No new
CDC/KISS log on rename UF2 `1378e98d…`. Last numeric air PASS remains G1
2026-12-01 on UF2 `2fba2419…`. Today's Mode 4 idle `#dbg` is not a frame
count.

## 2026-12-18 — Human: Mode 4 radio tests worked decently

Human observation (not a numeric gate): radio + Mode 4 was used and
"funcionaba decentemente bien". Aligns with G1 2026-12-01 air PASS
(`ov=0`, `half` 300–300.5/s, `dec=2/0/0`, 2 KISS). Does not replace
G0/G4/G5/R0, `-O3` compile-line check, or a counted TX soak.

## 2026-11-24 — F0_M0 M0 PASS CLOSED

STATUS works (id/pins/uptime). Long soak waived until decode exists. Return:
`return_architect_RXPLAN_F0_M0_PASS_2026-11-24.md`. Architect → F1.

## 2026-11-22 — BITCAP air: bits visible; need digi-spanning window

Instrument PASS (8192 raw+hdlc). HDLC 83% flag gaps not mod8. Mode1 offline
*first* 8k similar while full file ok=5. Next = longer/AF-triggered L2 capture.
Return: `return_architect_BITCAP_air_2026-11-22.md`.

## 2026-11-22 — BITCAP needed (bits before packets)

Human: must inspect bitstream to see failure mode. Counts only → BLOCKED.
Return: `return_architect_BITCAP_needed_2026-11-22.md`.

## 2026-11-22 — FS1 air PARTIAL → architect

g1 PASS (interval drain≈24037/s). g2 FAIL ok=kiss=0. LIVE1 already had
~24034/s intervals — FS1 not the decode cure. Return:
`return_architect_FS1_decode_still_2026-11-22.md`.

## 2026-11-22 — Architect briefing filed (LIVE1)

Full package for next design (levels explained; ruled-out levers; D49 next
handoff shape): `return_architect_LIVE1_briefing_2026-11-22.md`.

## 2026-11-22 — LIVE1 air PARTIAL → architect

g1+g2 PASS (`fifo_drop=0`, m/s live). g3 FAIL ok=kiss=0.
LIVE1 patches insufficient for decode. Return:
`return_architect_LIVE1_decode_still_2026-11-22.md`.

## 2026-11-22 — STOP stupid next-steps; demand LIVE1 not DEC1

Withdrawn: host-as-device, mandatory Mode4 dump, CDC PCM replay (non-production
paths / inert process). Numbers say: realtime closed; Profile A already
decodes Mode1 digi AF (`ok=5`); air `ok=0` ⇒ fix **live production path**,
not A+. Return:
`return_architect_STOP_DEC1_next_handoff_2026-11-22.md`.

## 2026-11-22 — Critical A/B: amplitude + “must A+” dead as air fix

`disc_20261122/`: Mode1→24k device Profile A offline `ok=5` at full, ×0.20,
×0.05. `atest -P A`→5; A+→6. Air `ok=0` is **not** explained by level or by
missing A+ on this PCM. Next: Mode4 ADC dump→offline. Return:
`return_architect_D47_premise_challenge_2026-11-22.md`.

## 2026-11-22 — Architect D48.1: actionable evidence

Numbers/analysis must drive the **next fix**, not just be correct. Inert
valid figures without implication for the solution = defect. Mission doc
updated § Actionable evidence.

## 2026-11-22 — Architect D48: tester mission hard rule

Human: reinforce tester rules — FAIL with numbers, critical analysis, right
tools; no cheap deductions. Normative
`docs/tester_mission_hard_rule.md` + updated `ROLE.md`.

## 2026-11-22 — Architect D47: A+ + decimate (decode)

RT2 return accepted. Realtime closed. Handoff
`RGNX_FW_APRS_TNC_RX_DW_DEC1`: A+ ×9 + decimate×2; fix level STAT; offline
ok A+≥A; air kiss_ok without fifo regress.

## 2026-11-22 — RT2 air PARTIAL → architect (decode)

gate0+1 PASS (`fifo_drop=0`, drain≈23k/s, pre=209). gate2 FAIL
`ok=kiss=0` with `bad_fcs`↑ bits↑. Return:
`return_architect_D46_RT2_decode_fail_2026-11-22.md`. Not CLOSE.

## 2026-11-22 — Architect D46.3: quality-first DSP ladder

Human: good decoder > mere timing. Guide
`docs/dsp_efficiency_decoder_quality.md`. RT2 = Rung 1 (same FIR math, no
memmove / CMSIS); keep prefilter; decimate before gutting BP.

## 2026-11-22 — Architect D46.2: measured → work line

Prefilter-off as primary **superseded by D46.3**.

## 2026-11-22 — Architect D46.1: offline bench, not flash-guess

Superseded by D46.2 (architect runs bench and picks the line).

## 2026-11-22 — Architect D46: ring push + timed budget

S2R FAIL accepted. Precalc ~17k vs 6.25k cyc/sample; memmove 432 floats.
Handoff `RGNX_FW_APRS_TNC_RX_DW_RT1`.

## 2026-11-22 — S2R air FAIL → architect (`fifo_drop` still)

Post-flash 120 s STAT: `core1=1` taps 209/57, but `fifo_drop` ~14.4k/s,
`drain_n` ~8.6k/s, FIFO stuck full, `ok=kiss=0`. Return:
`return_architect_D45_S2R_fifo_drop_2026-11-22.md`.

## 2026-11-22 — Architect D45.1: budget honesty

Human: ¿cálculo previo o a ciegas? Recorded: drop diagnosis measured;
`256×task_Hz≈11k/s` identity explains drops; core1/FIR cycles were
hypothesis. Normative § D45 budget arithmetic updated.

## 2026-11-22 — Architect D45: S2R realtime compromise

S2 `fifo_drop` return accepted. Handoff `RGNX_FW_APRS_TNC_RX_DW_S2R`:
core1/drain, keep 24 kHz Profile A, cap FIR RAM, defer A+9. Gates:
`fifo_drop≈0` then `kiss_ok`.

## 2026-11-22 — S2 air FAIL → architect (`fifo_drop`)

Mode 4 DW live: `rx=dw_a`, `ok=kiss=0`, `fifo_drop` 2.8k→1.6M / 120s.
Same digi OK on Mode1+atest. Return:
`return_architect_D44_S2_fifo_drop_2026-11-22.md`.

## 2026-11-22 — Device build FAIL → implementer

`./scripts/build.sh` FAIL: `direwolf.h` strlcat_debug/`__FILE__` in
vendor dsp/demod_afsk. Offline S0 still `dw_s0_ok=1`. No UF2.
`return_implementer_device_build_fail_2026-11-22.md` + note atop
implementer handoff.

## 2026-11-22 — Architect D44: Direwolf staged RX

Human rethink: Direwolf-closest decoder by stages + metrics. GPL OK.
Implementer `RGNX_FW_APRS_TNC_RX_DW_S0` first. pico_tnc primary superseded.

## 2026-11-22 — Architect D43: Measurement & Evidence Hard Rule

Human: hard rule for all roles — numeric tools only; no vibes/pleasing
shortcuts. Normative `docs/measurement_evidence_hard_rule.md` (D43).

## 2026-11-22 — Architect D42: CDT bypass A/B

Tester return accepted. Implementer `RGNX_FW_APRS_TNC_RX_CDT_BYPASS` only:
`cdt_lvl` + force-open gate; no threshold/demod edits. Then air A/B → 2a/2b/2c.

## 2026-11-22 — Architect D41.1: pico_tnc first (permissive)

P1a landed; air still FAIL → D42 CDT path.

## 2026-11-22 — Architect D41: RX field reset / proven path

Field decode FAIL; A+ frozen. Superseded pick by D41.1 (P1a now).

## 2026-11-21 — Architect D40.2 → implementer

Note accepted. Handoff `RGNX_FW_MODE4_PKT_LED_TWEAK2`: OFF **250** / GAP **50**;
hold 3000 unchanged.

## 2026-11-21 — Architect D40.1 tweak → implementer

Landed; superseded by D40.2 (+10 ms OFF).

## 2026-11-21 — Architect D40: packet OK = long OFF

D40.0 landed (220/80 + 2 s). Superseded widths by D40.1 tweak.

## 2026-11-21 — Architect D39: packet LED 150/150 + short on FCS

Code-review note accepted; D39 landed then polarity superseded by D40.

## 2026-11-21 — D40.2: +10 ms OFF → 250/50

Human: un poco más notorio. Tester OK: OFF_PKT **250**, GAP **50**, hold 3000.
Note `note_architect_D40_led_tweak2_2026-11-21.md`.

## 2026-11-21 — D40 tweak APPROVED: 240/60 + hold 3000

Human acepta. Pendiente architect/implementer constants.
Note `note_architect_D40_led_tweak_2026-11-21.md`.

## 2026-11-21 — LED: good packet → OFF largo (visión humana)

Human: persistencia retiniana → dips cortos se pierden; mejor **OFF largo**
con FCS-OK; idle/malo sigue **150/150**. Anula preferencia previa “bueno =
corto”. Note D39 actualizada → D40.

## 2026-11-22 — Device build FAIL (Direwolf vendor → implementer)

`./scripts/build.sh` dies in `direwolf.h` strlcat_debug/`__FILE__` while
compiling `vendor/dsp.c` + `demod_afsk.c`. Offline S0 `dw_s0_ok=1` OK.
No UF2. Note left for implementer:
`return_implementer_device_build_fail_2026-11-22.md`.

## 2026-11-22 — Live radio: oye, no decodifica (sin WAV)

Receptor AF → modo 4. STAT KISS: saturación luego nivel medio; siempre
`ok=0`/`kiss=0`, `bad_fcs`/`flag` continuos. Human: audio claro; squelch
debe quedar abierto; **WAV referencia no sirve**. Return architect
`return_architect_live_rx_fail_2026-11-22.md`. Monitor live en
`live_logs/stat_live_20261122_154211.log`.

## 2026-11-21 — D39: human no ve OFF corto; STAT sí 80

Código manda OFF_PKT=80 vs baseline 150 (Δ70 ms) — imperceptible. STAT
reporta `s_last_off_ms` (comandado). Note:
`note_architect_D39_short_off_invisible_2026-11-21.md`. Pedir OFF≪150.

## 2026-11-21 — Mode 4 bad/idle = 150/150 like modes 1–3

Human: paquete malo / mala decode = **150/150** (igual otros modos). Paquete
bueno = OFF más corto (↓→↓ sigue 300). Hoy 50/250 y 260/40 estaban mal.
**Métrica:** bueno = solo FCS-OK; malo/idle = sin FCS reciente; prohibido
promover por `af_pp`. Note code review § Normative metric.

## 2026-11-21 — Mode 4: human said keep pulse frequency, only OFF

Human: no cambiar frecuencia de pulsos en modo 4; solo tiempo OFF. Código
actual: TICK=300 fijo pero GAP=TICK−OFF → 40 vs 250 ms; ritmo percibido ≠
modos 1–3 (150/150). Constraint violada. Note code review actualizada.

## 2026-11-21 — OFF times only (human ask)

Depuración: mayoría **largos 260 ms** (no cortos 50). 260>50. No
relabel GOOD/BAD in that answer.

## 2026-11-21 — AF LED: ojos = STAT, mayoría OFF largo

Human: mayoría OFF largos. STAT: 260 casi siempre (incluso @51% ok=0 y
@95% ok=296). Señal de producto rota. Polaridad deseada: largo=sin
paquete, corto=FCS.

## 2026-11-21 — AF LED polarity (human)

Sin paquete / malo = OFF **largo** (como otros modos en frío). Paquete bueno =
OFF **corto**. Hoy está al revés (GOOD=260, BAD=50). Anotado en
`note_architect_mode4_af_led_code_review_2026-11-21.md`.

## 2026-11-21 — Fixture v2 matrix CLOSED

95/75/63/51%: decode floor ~63%; 51% ok=0 but LED mostly `pp_good`/260.
Confirms AF-LED assist issue with valid stimulus.

## 2026-11-21 — Fixture v1 bad: ~40s packets + ~80s silence

Human: WAV “2 min” looked empty after start. Confirmed: v1 had 41 pkts only
until t≈41.6 s then silence pad to 121 s — bad for loop benches; likely
contributed to D38 matrix `ok=0`. Regenerated **v2** (3 cycles, 116 pkts,
~117 s active). Old kept as `*_v1_sparse_pad.*`. Generator:
`fixtures/gen_afsk_rx_bench_2min.py`.

## 2026-11-21 — D38 matrix CLOSED → architect

95% done; matrix 51/63/75/95: LED GOOD sin FCS-OK. Return:
`return_architect_D38_af_led_matrix_2026-11-21.md`. Pedir: GOOD solo FCS o
assist mucho más estricto; CLR limpia hold.

## 2026-11-21 — D38 @95%: ok=0; LED 9/11 GOOD

`af_pp`~73–129 (picos ≥120); reasons pp_good/hold_exp/pp_bad; nunca `fcs`.
See `test_runs.md` D38-95.

## 2026-11-21 — D38 @63%: ok=0; LED 10/11 GOOD (1× hold_exp)

`af_pp`~85–116; off=260 casi todo; un BAD por `hold_exp`. Sin FCS-OK este
slice (antes D33@63 era marginal PASS). See `test_runs.md` D38-63.

## 2026-11-21 — D38 @51%: ok=0; LED GOOD↔BAD (mayormente GOOD)

`af_pp`~71–118; 9/11 GOOD off=260; 2/11 BAD off=50. Decode muerto; spikes
`pp≥120` entre polls re-arman hold. See `test_runs.md` D38-51.

## 2026-11-21 — D38 @75%: STAT OK; LED GOOD vs ok=0

Captura ~110s / 11× STAT: Laf/Lled OK. `af_pp`~80–125, `reason=pp_good`,
`led_off_ms=260` todo el rato; `ok=kiss=0`. Hold por assist `pp≥120` sin
FCS-OK; CLR no limpia hold. Matriz 63/loud pendiente.
See `test_runs.md` ID `RGNX_FW_MODE4_AF_LED_DEBUG D38-75`.

## 2026-11-21 — Architect D38: AF LED debug STAT

Debug-STAT note accepted. Implementer shipped
`RGNX_FW_MODE4_AF_LED_DEBUG`: RGNXDBG `Laf`/`Lled` with af_pp/good/hold/reason
and led_off_ms. Tester volume matrix in progress (75% done).

## 2026-11-21 — Architect D37: AF LED = packet quality metric

Mismatch + threshold notes accepted. Implementer
`RGNX_FW_MODE4_AF_LED_METRIC` (FCS-OK primary; hold fix; pp 120/80/40).

## 2026-11-21 — Architect D36: AF LED OFF contrast 260/50

Human: GOOD vs BAD looked alike at 220/80. Implementer pending
`RGNX_FW_MODE4_AF_LED_DUTY`: OFF_GOOD=260, OFF_BAD=50; TICK/count fixed.

## 2026-11-21 — Architect D33: FULL REVERT D32 → D31

Regress note accepted. New ID `RGNX_FW_APRS_TNC_RX_REVERT_D31`: undo all
W1–W5; restore D31 A+ live baseline. No partial DCD retune. Tester re-checks
73% + loud after flash.

## 2026-11-21 — Architect D32: quiet-gap yield order

H1 quiet note accepted. New ID `RGNX_FW_APRS_TNC_RX_WEAK`: prefilter, raw
`m−G·s`, conf gate, N=9; keep ~34% floor; protect loud/ref. Tester waits
for implementer offline re-proof then matrix 34/73/loud.

## 2026-11-21 — Architect rethink: D31 A+ multi-slicer

Abandon accepted. New ID `RGNX_FW_APRS_TNC_RX_APLUS`: clean-room Direwolf-class
relative mark/space + parallel space_gain slicers; offline O0/O1 before live;
no GPL vendor; no AGC-only sequel. Tester waits for implementer offline proof.

## 2026-11-21 — Mode 4 AF LED: human says imperceptible

D34/D35: GOOD=220 ms OFF vs BAD=80 ms @ TICK 300 — too subtle. Hold 10 s OK
in intent but transition hard to see. Note for architect:
`note_architect_mode4_led_readability_2026-11-21.md` (widen contrast / change
rhythm / attention on expiry).

## 2026-11-21 — Need live AF LED metric + OFF timer debug

Human: volume up/down vs blinks incoherent. Ask architect for RGNXDBG of
`af_pp`/`af_good`/`af_reason`/`led_off_ms` (etc.) like packet STAT.
`note_architect_mode4_af_led_debug_stat_2026-11-21.md`.

## 2026-11-21 — Mode 4 AF metric wrong vs live decode

D36 contrast OK; detector not. Bench decode at pp≈130–150 but GOOD needs
pp≥250 and pp≤180 forces BAD — cancels FCS-OK hold. Note:
`note_architect_mode4_af_metric_mismatch_2026-11-21.md`.
Threshold proposal: FCS-OK primary; pp assist ~120/80/40 —
`note_architect_mode4_af_metric_thresholds_2026-11-21.md`.

## 2026-11-21 — Mode 4 AF LED: OFF timing OK, must be eye-obvious

Human clarification: encoding by **apagado** duration is correct; 80 vs 220
ms is invisible. Widen contrast (TICK up if needed); keep 4 pulses. Note:
`note_architect_mode4_led_simplicity_2026-11-21.md`.

## 2026-11-21 — Mode 4 AF LED: too convoluted for naïve users

Human: whole OFF/TICK/hold scheme needs prior knowledge — wrong for field.
Want obvious metaphor (solid vs blink / slow vs fast) or split mode vs AF.
`note_architect_mode4_led_simplicity_2026-11-21.md`.

## 2026-11-21 — Lab CLOSED OK → field trials

Human closes lab tests OK. Baseline D33/D31 A+. Loud+73% PASS; quiet floor
documented (~63% edge). Next: field radio tests; report back if needed.

## 2026-11-21 — D33 REVERT CLOSED PASS (73% + loud)

Loud ok=65; 73% ok=5 kiss A01/C/H. D32 regress cleared. Quiet still open.

## 2026-11-21 — D32 WEAK matrix FAIL / REGRESS

35% / 73% / 95%: all `dcd=0`, 0 KISS. Breaks D31 ref+loud. CLOSED FAIL.
`return_architect_D32_regress_2026-11-21.md` — revert/retune DCD gate.

## 2026-11-21 — D31 H1: LOUD PASS, QUIET FAIL → no CLOSE

LOUD: ok=64 kiss_ok=25, full section A + more. QUIET 34%: ok=0. Ref 73%:
marginal 1 frame. H1 dual-level **not** met. Architect: weak-AF gap.
Note: `note_architect_D31_H1_quiet_gap_2026-11-21.md` (quiet improve w/o
breaking loud; modem **does** work at ref/loud).

## 2026-11-21 — D31 A+ first live ok=1 + KISS (PARTIAL)

One inject level ~110s: `ok=1` `kiss_ok=1`, KISS `RGNX-H-REPEAT` (ok2).
`flag`/`entered`/`bad_fcs` move. Section A 0 this window. Need quiet+loud
for CLOSE. TX host no-echo OK.

## 2026-11-21 — RX live decode ABANDONED (CLOSED FAIL)

Human stops D24–D30 patch spiral; will replan with architect.
`return_architect_rx_abandon_2026-11-21.md`. No more RX tester work until
a **new** handoff ID after rethink. TX/shell prior PASS unchanged.

## 2026-11-21 — Architect answer: D30 field-robust RX

Ops note accepted. Normative § Field-robust RX front-end + decision D30 +
implementer pending `RGNX_FW_APRS_TNC_RX_FIELD`. Quiet+loud CLOSE required;
AGC must move; CDT post-AGC; B1 adaptive `|dem|` slice. No “raise volume”.

## 2026-11-21 — D30 FIELD: front OK, still 0 frames

AGC max 8192, cdt=1, disc_tr↑, dem huge, adapt=1 — but ok=kiss=0.
`analysis_D30_front_ok_no_frame_2026-11-21.md` → architect (not CLOSE).

## 2026-11-21 — Ops constraint to architect: level is not constant

Human: cannot maintain constant AF volume; fixed-threshold product answer
is unacceptable. Note: `note_architect_rx_level_ops_2026-11-21.md`.
Acceptance must cover quiet+loud inject; AGC/CDT must track level.

## 2026-11-21 — D29 RX_LEVEL FAIL (AGC stuck + CDT pre-AGC)

A1 visible (8-bit adc 123…131). G1–G3 FAIL: ene/bits/disc/dem=0,
`agc_q8=256` forever. Code: `err>>7` never steps gain; CDT on pre-AGC
blocks demod. `analysis_D29_agc_cdt_2026-11-21.md` → architect.

## 2026-11-21 — D28 RX_PORT live FAIL (ok=0, 0 KISS)

Flashed D28; external `afsk_rx_bench_2min.wav` + CLR/STAT 95s: **ok=0**,
**0 KISS**, bits↑, abort/bad_fcs=0, ene/dcd vary, ADC span ~133 pp.
Return: `return_architect_rx_port_D28_2026-11-21.md`.
Deep code×STAT: `analysis_D28_stat_vs_code_2026-11-21.md` — frozen `dem`
(`disc_tr=0`); prefer align upstream `ADC_BIT 8` + raise inject level.

## 2026-11-21 — D28 FAIL: frozen dem → A1+AGC (D29)

Port live: disc_tr=0, ok=0, ADC pp≈133, ADC_BIT 12 vs upstream 8.
Architect **D29**: ADC_BIT 8 + digital AGC + dem_min/max. Implementer
`RGNX_FW_APRS_TNC_RX_LEVEL`.

## 2026-11-21 — RX strategy: port pico_tnc (D28 / R1)

D27 FAIL (ok=0, abort regress). Tester recommended R1. Architect **D28**:
BSD-3 amedes/pico_tnc RX @ 13200 Hz. Implementer `RGNX_FW_APRS_TNC_RX_PORT`.

## 2026-11-21 — L2: abort+align_slip, ok=0 → bit sync (D27)

D26 STAT PASS. L2: bits↑ ok=0 abort↑ align_slip↑ kiss_drop=0; L1 still PASS.
Architect **D27** mid-bit sync. Implementer `RGNX_FW_APRS_TNC_RX_SYNC`.

## 2026-11-21 — APRS TNC RX still 0 KISS after clock; need debug layers

RX_CLOCK live FAIL. Tester asked tone-first observability (L0 energy → L1
disc transitions → L2 HDLC → L3 KISS). Architect **D25** CDC `RGNX STAT` /
cmd `0x0C`. Implementer `RGNX_FW_APRS_TNC_RX_DEBUG`.

## 2026-11-21 — APRS TNC RX demod FAIL (baud clock; HW OK)

Inject/external WAV → 0 KISS. Offline: exact 9600 PASS, `1e6/104` FAIL.
Root: integer timer → 9615 Hz; phase-only sync. Architect **D24** hybrid
(true 9600 + RX freq assist). Implementer `RGNX_FW_APRS_TNC_RX_CLOCK`.

## 2026-11-20 — WSJT-X Test CAT FAIL (`unsupported VFO None`)

Human Mac WSJT-X + Hamlib 4.7.1: Rig TS-2000, port `cu.usbmodem104`, PTT CAT.
Get freq OK; set freq → `kenwood_set_freq: unsupported VFO None` with
`current_vfo=None`. Linux scripted suite had PASS on soft state.

Architect: `RGNX_FW_CAT_IF_HAMLIB_V1` (D20) — fix `IF;` length (38 wire) +
VFO byte for `kenwood_get_vfo_if`. Implementer pending; re-test WSJT-X Test
CAT after flash.

## 2026-11-20 — CAT mode partial PASS → soft state needed

Human/tester: PTT via CAT and RTS-ignore work. Apps set frequency; device
still answered fixed `FA`/`IF` stubs. Architect: `RGNX_FW_CAT_STATE_RAM_V1`
(D19) — RAM set/get for FA/FB/MD/IF. Implementer pending.

## 2026-11-19 — MODE_LED invisible (returned to architect; closed Option A)

Human: after flash, mode LED did not show expected pulse pattern.

Tester conclusion: GPIO0 mux conflict — MODE_LED PIO vs Waveshare UART0 TX /
`stdio_init_all()` reclaim. Compile was PASS; hardware LED FAIL.

Architect response: Option A — keep LED on GPIO0; forbid UART stdio on 0/1;
rewrote LED rules in `docs/device_modes_architecture.md`. Implementer pending
to remove `stdio_init_all`; then **re-test LED on hardware**.

See `handoff.md` / `test_runs.md` for this handoff.
