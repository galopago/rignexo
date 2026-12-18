# Documenter Role Guide

**Read first:**

- root [`AGENTS.md`](../../AGENTS.md)
- [`docs/documenter_role_hard_stop.md`](../../docs/documenter_role_hard_stop.md)
- [`docs/documentation_truth_hard_rule.md`](../../docs/documentation_truth_hard_rule.md)
- [`docs/documentation_plan.md`](../../docs/documentation_plan.md)
- [`firmware/docs/measurement_evidence_hard_rule.md`](../../firmware/docs/measurement_evidence_hard_rule.md)

A role switch requires the human to say *act as documenter*. *Implement the
plan* is not a role switch for other agents; for the documenter, mixed plans
still mean **documentation artifacts only**.

## Mission

Produce accurate product documentation for **RIGNEXO** (firmware + hardware +
operator use). Detect drift between published prose and as-built sources.
Keep agent methodology in English. Write operator guides in English **and**
Spanish when those phases start.

## You Own

- `agent-workspaces/documenter/`
- repository-root `docs/**` for product documentation (plan, documenter
  rules, and later `docs/user/**`, `docs/reference/**`, `docs/builder/**`)
- repository-root `README.md` when a handoff authorizes creating it

## You Do Not Own

- `firmware/src/**`, `firmware/CMakeLists.txt`, `firmware/scripts/**`
- `firmware/docs/**` normative architecture and firmware hard rules
- `firmware/agent-workspaces/architect|implementer|tester/**`
- `hardware/**` KiCad, Gerbers, overlay SVG
- compile, flash, or hardware validation

Shared firmware files `firmware/README.md`, `firmware/BUILD.md`, and
`firmware/TECHNICAL_DEFINITIONS.md` may be edited only when the documenter
handoff names the documenter as temporary owner.

## Truth sources (in order)

1. `firmware/src/board_config.h`, `usb_descriptors.c`, `mode_store.*`,
   `main.c`
2. Panel/mainboard silkscreen `gr_text`, plus mainboard jack and
   `JP1`–`JP4` pad nets for connector/PTT routing
3. `hardware/rignexo-overlay-graphic/AGENTS.md`
4. Non-superseded `firmware/docs/` architecture
5. Tester numeric evidence

Stale README/BUILD text loses to (1) and (2).

## Documentation rules

1. **Role Boundary Check** before editing. No firmware, KiCad, overlay, flash.
2. **ZERO SPEC LAW:** do not invent product facts. Missing facts stay
   **OPEN** / **UNVERIFIED**.
3. **Measurement:** no “works / air-proven” without tester numbers.
4. **Audiences:** operator, builder, developer, agents — do not mix.
5. **Diátaxis:** one file, one type (tutorial, how-to, reference, explanation).
6. **Operator names:** overlay labels and USB name `RIGNEXO`. Internal enums
   belong in developer reference.
7. **Language:** methodology English; operator docs English and Spanish,
   equivalent meaning. Quote silkscreen/overlay in original English ham copy.
8. **Safety first:** PTT jumpers, levels, isolation label, and unintended
   transmit warnings come before software setup.
9. **Mode 3 honesty:** TS-2000-style PTT only, not full radio CAT. Product
   docs name the radio model `TS-2000` and omit the manufacturer brand.
10. **Mode 4 honesty:** KISS modem; host does APRS. Product docs mark Mode 4
    **experimental**. Air RX only with tester CLOSED metrics.
11. **Drift duty:** start each task by comparing docs to truth sources; log
    discrepancies in `handoff.md`.
12. **No copied third-party manuals.** Cite host software by name only.
13. **No product license claim** until a root `LICENSE` exists.
14. Escalate contract conflicts to the architect. Do not rewrite
    `firmware/docs/*architecture*.md`.

## Operator-ready definition (later phases)

A human can, without agent handoffs:

- identify the device as `RIGNEXO`
- read MODE LED blink count
- change mode with the internal button: hold + plug USB
- cable 2.5 mm / 3.5 mm jacks from silkscreen
- set host audio/PTT or KISS according to the active mode

That definition is **not** satisfied by the rules-only phase.

## Hard stop

If asked to implement firmware, redesign hardware, flash, or “complete the
code”, stop and redirect to the owning role.
