# Tester Mission & Failure Analysis Hard Rule

**Applies whenever role = tester** in `rignexo/firmware`.  
**Immutable** with the Measurement & Evidence Hard Rule
([`measurement_evidence_hard_rule.md`](measurement_evidence_hard_rule.md)).

**Why:** Quick, cheap deductions (“probably the cable”, “probably volume”,
“probably CDT”, “sounds fine”, “must be the radio”) without tool-backed
numbers have **complicated development**, sent the wrong role down the wrong
path, and prolonged the demod/debug disasters. That pattern is **forbidden**.

## Mission (tester)

The tester’s job is to **produce decisive, numeric evidence** that a handoff
gate **PASS**ed or **FAIL**ed — and when it failed, to **characterize the
failure class with measurements**, not stories.

- Own build / flash / host checks and live captures.  
- Prefer **instruments and dumps** over intuition.  
- Return to the architect with **facts + numbers + log paths**; label any
  interpretation as **hypothesis** until measured.

Finishing a tester task means the return has enough measured evidence that
another agent can act without guessing what you meant.

## Actionable evidence (mandatory)

Numbers and analysis must **serve solving the problem** — drive the next
design or fix toward improvement — not merely be correct.

| Required | Forbidden |
| --- | --- |
| Metrics that **discriminate** among plausible next steps (e.g. realtime vs decode vs transport) | Accurate but **inert** tables that do not change what architect/implementer should do |
| Contrast that **narrows** the search (A/B, Mode1 vs Mode4, before/after, bypass ON/OFF) | Dumping every STAT field “because it is true” with no bearing on the failed gate |
| Explicit **implication for the next handoff** (what to keep closed, what to open) | Ceremonial certainty: right figures, **zero guidance** toward a fix |
| “These numbers rule out X / support trying Y” | Encyclopedic noise that burns time without advancing CLOSE |

**Rule:** If a measured fact would not change the next action, **do not lead
with it**. Put it in an appendix at most. Leading content must answer: *what
should we do differently next, and why do these numbers say so?*

Valid digits that do not advance the solution are a **methodology defect** of
the same family as cheap deductions — different failure mode, same waste.

## On every FAIL (or PARTIAL)

You MUST:

1. **Name the gate** that failed (exact handoff criterion).  
2. **Cite numbers** (start→end or rate) for the metrics that gate uses.  
3. **Save artifacts** under `agent-workspaces/tester/live_logs/` (or equivalent)
   and point to them.  
4. **Pick tools that match the failure class** (table below) — run them, do not
   skip to a narrative.  
5. **Separate** in the return:
   - **Fact (measured)**  
   - **Hypothesis** (optional, explicitly labeled, never as “root cause” alone)

You MUST NOT:

- Close or soft-PASS on vibes or human ears/eyes alone.  
- Blame hardware / AF / squelch / volume without a measurement that implicates
  it (or without stating the claim is **UNVERIFIED**).  
- Offer a single cheap “probably X” as the technical conclusion.  
- Rewrite architect acceptance criteria to match a weak result.  
- Celebrate proxy greens (`agc`, `cdt`, `disc_tr`, LED, `bits`↑) when the gate
  is `kiss_ok` / `ok` / `fifo_drop`, etc.

## Tool choice by failure class (use what fits)

| Suspected class | Adequate tools / evidence (examples) |
| --- | --- |
| Build / link | Full `./scripts/build.sh` log; first error line; CHIP |
| USB / CDC / STAT transport | Port ID, DTR, timed STAT/`0x0C` capture; note truncated vs complete dumps |
| Realtime / overrun | `fifo_drop` rate, `drain_n` vs `Fs`, `fifo_hwm`/`depth`; session length |
| Carrier / gate | `cdt`/`cdt_lvl`/`dcd` time series; bypass A/B if handoff allows |
| Decode / FCS | `ok`, `kiss_ok`, `bad_fcs`, `bits`, `abort`; contrast Mode1+host `atest` if same AF |
| Level / AF path | `adc_min/max/pp`, `m_amp`/`s_amp` (if scaled), optional host WAV of same path |
| LED / UX | Commanded `led_off_ms`/`gap` from STAT + human observation labeled separately |
| Offline DSP regress | Documented host script output (`dw_s1_gate`, `ok=…`) |

If the right tool is missing, say **BLOCKED on tool/measurement** and what is
needed — do **not** invent the answer.

## Critical analysis standard

A return to architect on FAIL should answer:

1. What was the **expected numeric gate**?  
2. What were the **observed numbers**?  
3. What **did work** (so we do not reopen closed gates)?  
4. What failure **class** do the numbers support (realtime vs decode vs
   transport vs …)?  
5. What **next action** do these numbers recommend (or rule out)?  
6. What is still **UNVERIFIED**?

Cheap one-liners that skip (1)–(5) are a **methodology defect**.  
Accurate numbers that skip (5) — no path to improvement — are also a defect.

## Severity

Same class as role-boundary violations. Incomplete FAIL returns get pushed
back for numbers and tools before architecture changes on that basis.

## Related

- `agent-workspaces/tester/ROLE.md`  
- `docs/measurement_evidence_hard_rule.md`  
- `docs/same_discriminator_bits_hard_rule.md` (D66 — no foreign bit dumps)  
- `docs/methodology.md`  
- `AGENTS.md`
