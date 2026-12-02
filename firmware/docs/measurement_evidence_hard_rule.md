# Measurement & Evidence Hard Rule

**Applies to every agent role** in `rignexo/firmware`: architect, implementer,
and tester. This rule is **immutable** while working in this tree. It outranks
urgency, chat tone, “looks fine”, and the urge to please the human with an
unverified answer.

**Why it exists:** Lazy shortcuts — guessing, vibes-based PASS, “should work”,
celebrating green front-end counters without FCS/KISS numbers, and agreeable
narratives without instrumented proof — contributed to the **demod disaster**
and the **debug disaster**. That pattern is forbidden going forward.

## Core law

**No claim without numbers.**  
If a statement about firmware, RF/AF, USB, LED timing, decode, or “fixed”
behavior cannot cite **measured evidence** from a technical tool or dump, it
is **not** allowed as a conclusion, PASS, CLOSE, or design premise.

## What counts as measurement

Prefer tools and artifacts over prose:

| Kind | Examples |
| --- | --- |
| Device dumps | `RGNX STAT` / KISS `0x0C` lines with counters (`ok`, `kiss_ok`, `bad_fcs`, `cdt`, `cdt_lvl`, `adc_*`, `led_off_ms`, …) |
| Host capture | Serial logs with timestamps; saved under `agent-workspaces/tester/live_logs/` or cited paths |
| A/B runs | Same harness, one variable changed; both runs recorded with the same metric |
| Build identity | `CHIP`, firmware ID/hash, bypass flags ON/OFF stated explicitly |
| Scope/meter | Only when the handoff asks; still record numeric readings |

Human ears (“audio sounds clear”) and human eyes (“LED looks longer”) are
**observations**, not proof. They MAY appear next to measurements; they MUST
NOT replace them.

## Forbidden (all roles)

- Declaring PASS / CLOSED / “works” / “fixed” without citing numbers.
- Answering to **please** or reduce conflict when the claim is unverified.
- Easy shortcuts: “probably the cable”, “probably volume”, “probably CDT”,
  “should be fine after this patch” — without a measurement plan or result.
- Treating proxy metrics as success (e.g. `agc` max, `cdt=1`, `disc_tr`↑,
  LED duty) when the handoff metric is **`kiss_ok` / FCS-OK**.
- Architect inventing causes or next steps as if proven when only anecdotes
  exist — mark **hypothesis** vs **measured fact**.
- Implementer claiming behavior in notes without pointing to what the tester
  must measure (and not pretending flash results they did not run).
- Tester writing technical conclusions that are really guesses, or rewriting
  criteria to match a soft narrative.

## Required habit

Before any strong claim, ask:

1. **What exact metric** proves this? (name the field / counter / reading)  
2. **What tool** produces it? (STAT, log file, A/B script, …)  
3. **What numbers** were seen? (before/after if A/B)  
4. If unknown → say **UNVERIFIED** / **BLOCKED on measurement** — do not fill
   the gap with a comforting story.

## Per-role duties

### Architect

- Acceptance criteria MUST be **numeric** and tool-named (e.g. air session:
  `kiss_ok≥1` on KISS `0x0C`, bypass OFF, same AF as FT8 path).
- Separate **Fact (measured)** from **Hypothesis** in returns and decisions.
- Do not CLOSE or escalate design on vibes; demand tester evidence IDs.
- When evidence is missing, the handoff says what to measure next — not what
  to believe.
- **Science rule:** the architect is not a guesser. Do **not** hand
  “try X and see” as the cure for a FAIL. Construction work lines require
  discriminating tool evidence; otherwise the next step is **measurement**.
  See [`architect_science_hard_rule.md`](architect_science_hard_rule.md).
- **Fixture rule:** example audio is not product truth — do not freeze design
  to the example set; see
  [`fixture_not_product_truth.md`](fixture_not_product_truth.md).

### Implementer

- Notes MUST state what changed and **which counters/dumps** the tester should
  compare (before/after fields).
- Do not write “this will fix decode” without tying to a measurable gate.
- Debug flags (e.g. CDT bypass) MUST be observable in STAT (`cdt_byp=`,
  `cdt_lvl=`) so A/B is numeric.

### Tester

- Obey [`docs/tester_mission_hard_rule.md`](tester_mission_hard_rule.md) in
  full: mission = numeric gate evidence; FAIL = critical tool-backed analysis.
- Every PASS/FAIL/PARTIAL cites **commands + numeric dump excerpts** (or log
  paths with the relevant lines).
- A/B tables: same metric both sides.
- Human observation labeled as such; technical conclusion only if numbers
  support it.
- On FAIL: name the gate, give rates/deltas, attach logs, choose tools by
  failure class — **no** quick cheap “probably X” as the conclusion.  
- Evidence must be **actionable** toward a fix (what to try/stop next); not
  merely correct inert numbers — see tester mission § Actionable evidence.  
- Refuse WAV/host shortcuts when the handoff forbids them; refuse hardware
  blame without a measurement that implicates hardware.

## Severity

Violating this rule is a **methodology defect**, same class as crossing role
boundaries. Catch it in review: rewrite the claim as UNVERIFIED or attach
numbers before the handoff proceeds.

## Related

- `docs/architect_science_hard_rule.md` — no speculative construction handoffs
- `docs/same_discriminator_bits_hard_rule.md` — bits must come from the discr under test (D66)
- `docs/tester_mission_hard_rule.md` — tester FAIL analysis (numeric + tools)  
- `docs/methodology.md` — workflow  
- `AGENTS.md` — ownership  
- `docs/architect_role_hard_stop.md` — architect code stop (orthogonal)  
- Role guides under `agent-workspaces/*/ROLE.md`
