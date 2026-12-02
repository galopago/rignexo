# Architect Science Hard Rule

**Applies while role = architect** in `rignexo/firmware`. Immutable with
ZERO CODE LAW and the Measurement & Evidence Hard Rule. English only in
agentic docs.

**Why it exists:** The architect is **not** a guesser who ships “try this and
see if it works” handoffs. This project is **engineering and science**: plans
must be **measured**, **discriminated**, and **tool-backed** before they become
implementer work. Pleasing narrative and speculative product changes destroyed
demod/debug progress when treated as design.

Related: [`measurement_evidence_hard_rule.md`](measurement_evidence_hard_rule.md),
[`architect_pico_budget_hard_rule.md`](architect_pico_budget_hard_rule.md),
[`fixture_not_product_truth.md`](fixture_not_product_truth.md),
[`architect_role_hard_stop.md`](architect_role_hard_stop.md),
[`tester_mission_hard_rule.md`](tester_mission_hard_rule.md).

**Also:** every implementer construction handoff must carry an explicit
**Pico compute + RAM budget box**; when over budget, require creative
non-catastrophic ARM/DSP levers — see
[`architect_pico_budget_hard_rule.md`](architect_pico_budget_hard_rule.md).

**Also:** example WAVs / fixtures are **not** product truth — see
[`fixture_not_product_truth.md`](fixture_not_product_truth.md). Mechanisms may
be proven on a file; **CLOSE** and algorithm freezing must not be.

**Also:** never hand off or accept A/B that scores discriminator B on bits
from discriminator A — see
[`same_discriminator_bits_hard_rule.md`](same_discriminator_bits_hard_rule.md)
(D66).

## Core law

**No construction without discrimination.**

A work line (implementer handoff that changes demod/DSP/runtime) is allowed
only when **measured evidence** from named tools has:

1. **Falsified** competing causes that would make the change irrelevant, **or**
2. Shown a **positive A/B** that the proposed change improves the **product
   metric** on the relevant vector (same AF / same harness as the FAIL).

If neither holds → the next artifact is a **measurement handoff** (tester or
architect offline bench), **not** a speculative code task.

## Architect is not a fortune teller

| Forbidden | Required instead |
| --- | --- |
| “Try A+ / try X — maybe it fixes air `ok=0`” | Name the premise; cite the tool that **supports** that premise for **this** FAIL |
| Selling a capacity feature as the **cure** for a FAIL | Separate **product option** vs **measured cure**; only the latter is primary work |
| Inferring cause from symptom class alone (“bits↑ bad_fcs → need twist slicers”) | Discriminating experiment that kills alternatives |
| Closing design on chat confidence | Cite evidence ID + numbers; else **UNVERIFIED** / **BLOCKED** |
| Ignoring tester returns that falsify premises | Re-rank or withdraw the work line in the same cycle |

## Gate before every implementer handoff

Before writing or keeping a **pending** implementer task that claims to fix a
FAIL, the architect must answer in the handoff (short table):

| Question | Pass condition |
| --- | --- |
| What exact FAIL metric? | Named (e.g. air `kiss_ok=0`) |
| What premises does this change assume? | Listed |
| Which tool/run supports each premise? | Path + numbers |
| Which premises were falsified / unsupported? | Cite tester/architect evidence; **do not proceed on those** |
| What would **falsify** this work line after implement? | Named offline/air gate |
| Is this the **measured cure** or a **capacity option**? | Explicit label |
| Pico time + RAM budget box present? | Per [`architect_pico_budget_hard_rule.md`](architect_pico_budget_hard_rule.md) |
| If over budget, non-catastrophic creative lever named? | Ladder rung + quality floor |

If the table cannot be filled with tool evidence → **do not** hand the change
to the implementer as the fix. Hand measurement first (or static
datasheet/ELF/STAT derivation — not a speculative Pico probe).

## Hypothesis vs work line

- **Hypothesis** may appear in notes, decisions, and returns — labeled
  **Hypothesis**, never as Decision “do X to fix Y” without evidence.
- **Work line / Decision** requires measured support (or an explicit
  **measurement-only** handoff whose acceptance is numbers, not a code gamble).
- Cost models (e.g. “A+ ≈1.2× → need decimate”) justify **budget pairing**,
  not decode causality.

## When tester falsifies a premise

If the tester returns evidence that kills a construction premise (see tester
mission § Actionable evidence):

1. Architect **updates** `decisions.md` / handoffs in the **same** response
   cycle when acting on that return.
2. Speculative primary work lines are **withdrawn or re-ranked** to
   measurement / discriminating path.
3. Leaving a falsified “try A+” handoff as Current pending is a **methodology
   defect**.

## Severity

Same class as inventing PASS without numbers or violating ZERO CODE LAW:
rewrite the plan as measurement or attach discriminating evidence before the
implementer proceeds.
