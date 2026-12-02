# Fixture / Example Audio ≠ Product Truth

**Applies to every role** in `rignexo/firmware` (architect especially when
choosing work lines). Immutable with the Measurement and Architect Science
hard rules. English in agentic docs.

**Why it exists:** Example WAVs, Mode1 captures, bench fixtures, and offline
`ok=N` on a named file are **probes** — not the product. Locking algorithms,
thresholds, clocks, or “done” criteria to that set produces a demos-of-one-file
device, not a TNC.

## Core law

**Fixtures are instruments, not the destination.**

The product goal is to decode **variable real-world Bell-202 / APRS AF** on the
production path (changing stations, levels, twist, noise, timing), with
**adaptability** in the stack (AGC, robust demod, sample clock that matches
reality, etc.). It is **not** to decode only one recorded trama or one golden
WAV.

## What fixtures may be used for

| Allowed use | Example |
| --- | --- |
| Regression / non-regression | Offline `ok` must not collapse vs a prior baseline after a change |
| Discrimination / A/B | Same file, one variable changed → support or kill a **mechanism** |
| Amplitude / rate stress | Scale or resample a capture to probe a hypothesis |
| Compare engines | Host `atest` vs device Profile A on the same PCM |
| Pre-air corpus screen | WA8LMF / multi-track bank to kill bad algorithms before RF (D68) — still not CLOSE |

## Forbidden

- Treating any single WAV / Mode1 dump / bench fixture as **absolute truth**
  for product behavior.
- Declaring product CLOSE solely because `ok≥1` on that file (air / field gate
  still required when the handoff is Mode 4 RX).
- Hard-coding thresholds, gains, Fs, filter lengths, or slicer counts so they
  **only** fit the example set (“works on `m1_24k_x020.wav`, ship it”).
- Refusing adaptability (e.g. AGC, clock discipline, multi-condition robustness)
  because “the fixture already passes at one amplitude.”
- Architect work lines whose acceptance is **only** “decode this capture”
  with no path to variable AF.
- Using an **air PCM / digi dump** as the product target (“make this dump
  `ok≥1` then ship”) — same defect as a golden WAV. Demod MUST stay
  **agnostic** to any single station/capture; dumps are probes only.
- **AIRREC / ADC grabador** (`RXPLAN_AIRREC1`): allowed as a **measurement
  instrument** to inspect live AF and re-demod offline (D66). Forbidden to
  treat that recording as CLOSE or to freeze the algorithm to it (D71).

## How this interacts with science (D49)

- A fixture A/B may **justify a mechanism** (e.g. Fs mismatch kills decode on
  this vector → fix the clock). That does **not** make the fixture the product
  spec.
- After the mechanism is fixed, **CLOSE** remains the product metric on **air /
  live** variable AF (`kiss_ok≥1` with realtime), not “fixture green forever.”
- Capacity options (e.g. A+) stay labeled capacity until measured on the
  **product** path — not because a fixture “almost” needs them.

## Architect / implementer / tester duties

| Role | Duty |
| --- | --- |
| Architect | State product CLOSE on live/variable AF; cite fixtures only as evidence for mechanisms; require adaptability where AF varies |
| Implementer | Do not bake one-file constants into production demod; note what remains adaptive |
| Tester | Prefer air/known digi for CLOSE; fixture results are supporting evidence, not a substitute when the handoff forbids it |

## Severity

Same class as speculative “try X” construction: rewrite the handoff so the
product goal and adaptability are explicit before implementer proceeds.

## Related

Measured open-squelch / digi burst **reference** (methods + numbers + logs):
[`aprs_rx_field_signal_reference.md`](aprs_rx_field_signal_reference.md).
Use it to understand the signal class; do not freeze the product to one table.
