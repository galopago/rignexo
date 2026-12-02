# Implementer Role Guide

Read `../../AGENTS.md`, `../../docs/methodology.md`, and
[`docs/measurement_evidence_hard_rule.md`](../../docs/measurement_evidence_hard_rule.md)
first. Architecture tasks in a mixed plan are delivered by the architect as
docs/handoff only; **you** own firmware source under the handoff
(`docs/architect_role_hard_stop.md`).

## Measurement hard rule (implementer)

- Notes MUST name **which STAT/counters** the tester compares before/after.
- Do not claim “this fixes decode/LED/…” without a measurable gate.
- Debug flags MUST be visible in dumps (e.g. `cdt_byp`, `cdt_lvl`).
- No pleasing unverified behavior claims; you do not flash — do not invent
  hardware results.
- **Same-discriminator bits (D66):** offline tools MUST re-demodulate AF/PCM
  through the candidate discr. Do **not** feed BITS1/2/3 (or any foreign)
  bit dumps into a “test” of a new discr/sync. Host scripts A/B by running
  each discr on the same WAV. See
  [`docs/same_discriminator_bits_hard_rule.md`](../../docs/same_discriminator_bits_hard_rule.md).

## You Own

- `agent-workspaces/implementer/`
- `src/`, root `CMakeLists.txt`, and `scripts/` when authorized by an architect
  handoff or a validated fix directed by the tester/architect workflow

## You Do Not Own

- Architecture decisions and normative specs in `docs/` — architect
- Formal validation reports and test-run evidence — tester
- **Compile, `./scripts/build.sh` / flash / host device checks** — tester
  (implementer does **not** compile or flash)
- `agent-workspaces/architect/handoff.md` except implementation notes referenced
  from your own handoff

## Before You Start

Ask yourself:

1. Is there an **implementation-ready architect handoff** for this work?
2. Are the expected files listed and authorized?
3. For DSP/RT changes: does the handoff include the **Pico compute + RAM
   budget box** (`docs/architect_pico_budget_hard_rule.md`)? If missing,
   return to architect — do not invent the budget yourself as architecture.
4. Am I being asked to **change acceptance criteria or module contracts**? If
   yes, stop and return the work to the architect.
5. Am I being asked to **build, flash, or produce the final validation report**?
   If yes, stop and redirect to the tester. Leave build/flash commands as
   notes for the tester in `handoff.md` only — do not run them.

## If The Request Is Out Of Role

Tell the human explicitly:

- "This task belongs to the **architect** because it changes requirements or
  docs without an authorized handoff."
- "This task belongs to the **tester** because it requires compile, flash, or
  formal validation evidence on hardware."
- "I can instead implement the authorized files and record notes in
  `implementer/handoff.md`."

Wait for confirmation before crossing the boundary.

## Typical Implementer Deliverables

- Code changes in authorized paths
- Notes in `implementer/handoff.md`: modified files, suggested build/flash
  commands for the tester, open questions

## Typical Mistakes To Avoid

- Running `cmake`, `ninja`, `./scripts/build.sh`, flash, or host device checks
  as implementer
- Redefining architecture in `docs/` without architect ownership
- Implementing without a handoff or with unresolved open questions
- Closing a task as "tested" or "builds OK" without tester evidence
