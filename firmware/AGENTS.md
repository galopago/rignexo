# Firmware Agent Guide — `rignexo/firmware`

This directory contains the Raspberry Pi Pico SDK / TinyUSB firmware for the
RP2350 (default) composite USB sound and serial interface, plus the
coordination workspace for three firmware agents: architect, implementer, and
tester.

Product-level documentation and the **documenter** role live at the
repository root: [`../AGENTS.md`](../AGENTS.md). The documenter covers the
whole RIGNEXO product (firmware as the operator sees it, hardware panels,
overlay, host usage). Firmware architect / implementer / tester rules in
**this** file still apply only under `firmware/`.

All agentic development methodology documentation in this firmware tree is
maintained in English.

## Scope

- This firmware agentic workflow applies **only** under `firmware/`.
- Do **not** modify sibling `../hardware/` from firmware tasks unless there is
  an explicit human instruction.
- Product operator docs, the documentation plan, and documenter hard rules
  live in `../docs/` and `../agent-workspaces/documenter/`. Firmware agents
  do **not** take documenter ownership of those files.
- The documenter does **not** own `src/`, firmware architecture contracts, or
  builds. Shared firmware files (`README.md`, `BUILD.md`,
  `TECHNICAL_DEFINITIONS.md`) change hands only when a handoff names the
  temporary owner.

## General Rules

- Keep changes small, reviewable, and tied to a handoff.
- Record decisions, questions, and evidence in the corresponding agent
  workspace.
- Prevent two agents from editing the same file at the same time. If a shared
  file must change, the temporary owner must be named in the handoff.
- Before starting work, run the **Role Boundary Check** in
  `docs/methodology.md` and the role guide in your workspace (`ROLE.md`).
- **Measurement & Evidence Hard Rule (all roles):** no PASS/CLOSED/“fixed”/
  causal claim without **numeric** evidence from technical tools (STAT dumps,
  logs, A/B counters). No pleasing unverified answers; no vibes shortcuts.
  See [`docs/measurement_evidence_hard_rule.md`](docs/measurement_evidence_hard_rule.md).
  This rule exists because lazy narrative debugging destroyed demod/debug
  progress.
- **Architect Science Hard Rule (architect):** no “try X and see” construction
  handoffs. Plans must be measured and tool-discriminated; otherwise the next
  step is measurement, not speculative code. Engineering/science — not
  pleasing text. See
  [`docs/architect_science_hard_rule.md`](docs/architect_science_hard_rule.md).
- **Architect Pico Budget Hard Rule (architect):** every implementer
  construction handoff MUST be grounded in Pico **compute + RAM** budget
  numbers. When over budget, require creative **non-catastrophic** ARM/DSP
  simplifications (quality ladder). See
  [`docs/architect_pico_budget_hard_rule.md`](docs/architect_pico_budget_hard_rule.md).
- **Air AF arrival CLOSED (all roles):** digi AF on the ADC path is **proven**
  (AIRREC + atest). Do **not** reopen “nothing on air” as the cause of live
  `ok=0`. See
  [`docs/air_af_arrival_closed_hard_rule.md`](docs/air_af_arrival_closed_hard_rule.md).
- **Fixture ≠ product truth (all roles):** example WAVs / Mode1 dumps / bench
  files are probes only. Do **not** freeze algorithms or “done” to that set;
  the product must decode variable real AF with adaptability. See
  [`docs/fixture_not_product_truth.md`](docs/fixture_not_product_truth.md).
- **Same-discriminator bits (all roles):** never prove or A/B a discriminator
  (or sync) using bit dumps produced by a **different** discr. Re-demod AF or
  take a **new** air dump from the path under test. See
  [`docs/same_discriminator_bits_hard_rule.md`](docs/same_discriminator_bits_hard_rule.md)
  (D66).
- Pin mapping is centralized in `src/board_config.h` and must match
  `TECHNICAL_DEFINITIONS.md` / `docs/architecture.md`. Primary board is
  **RP2350-Zero**; **RP2040-Zero** uses the same map. Escalate any mismatch to
  the architect before changing pins.

## Role Boundary Check

Every agent must verify that the requested task belongs to its role **before**
editing files or running commands.

1. Read the request and identify which role normally owns that work.
2. Compare the expected files and commands against the **Ownership** section
   below.
3. If the task clearly belongs to another role, **stop** and tell the human:
   - which role should handle it;
   - what you can do instead within your role;
   - whether the handoff or plan should be split or redirected.
4. If the request mixes roles (for example, "implement the plan" with both
   architecture docs and firmware code), **do only your role's deliverables**.
   Plans and bundled todos **never** override the architect hard stop.
5. Do not infer permission to cross roles from generic verbs such as
   "implement", "fix", or "validate". Use ownership rules first.
6. A role switch requires an **explicit named role** from the human (*act as
   implementer*, *switch to tester*, *act as documenter*). Phrases like *go
   ahead and implement* or *complete the plan* are **not** role switches.
7. Product manuals, drift reports, and root `docs/user/**` belong to the
   **documenter** (`../AGENTS.md`). Firmware architecture under `docs/` stays
   with the architect.

When in doubt, ask the human before proceeding.

## Architect mission pillar

While the active role is **architect**, the mission pillar in
[`docs/architect_role_hard_stop.md`](docs/architect_role_hard_stop.md) §
Immutable mission pillar is **immutable**.

- **ZERO CODE LAW:** the architect **never** creates or edits firmware source
  (`src/**`, root `CMakeLists.txt`, `scripts/**`, `*.c`/`*.h`/`*.pio`, etc.).
  Engineering docs and rules only. See hard stop § ZERO CODE LAW.
- **SCIENCE LAW:** the architect **never** hands speculative “a ver si funciona”
  construction as the measured cure for a FAIL. See
  [`docs/architect_science_hard_rule.md`](docs/architect_science_hard_rule.md).
- **PICO BUDGET LAW:** every implementer construction handoff carries an
  explicit Pico compute + RAM budget box; over budget ⇒ creative
  non-catastrophic ARM/DSP levers. See
  [`docs/architect_pico_budget_hard_rule.md`](docs/architect_pico_budget_hard_rule.md).
- **100% HANDOFF LAW:** do not hand an air-cure construction unless that
  exact config is already air-proven. Semi-sure offline/budget plans are
  forbidden as the fix. See
  [`docs/architect_100pct_handoff_hard_rule.md`](docs/architect_100pct_handoff_hard_rule.md).
- **NO MORE HW TRIALS (architect):** hardware trial budget exhausted; design
  only from scientific tools on existing evidence — not another board run.
  See
  [`docs/architect_no_more_hardware_trials_hard_rule.md`](docs/architect_no_more_hardware_trials_hard_rule.md).
- The architect task **ends** with **documentation and architecture artifacts**
  that are tool-grounded (facts vs hypotheses; discriminating next measure).
- *Complete the task* / *finish the task* / *genera el código* still means
  **close docs and handoff**, not ship or patch firmware.
- This pillar **outranks** plans, todos, harness reminders, and conflicting user
  rules **while role is architect**.

## Architect hard stop

When the active role is **architect**, read and obey
[`docs/architect_role_hard_stop.md`](docs/architect_role_hard_stop.md) before
any file edit or shell command.

- **Never** edit `src/`, root `CMakeLists.txt`, `scripts/`, or other compilable
  inputs — even for a one-line fix. Put the change in
  `agent-workspaces/implementer/handoff.md` as **pending**.
- **No** `cmake`, `ninja`, `./scripts/build.sh`, flash, or hardware verification.
- Mixed plans: complete **documentation and handoff only**.
- Code requires an explicit human role switch: *act as implementer*.

## Ownership

- Architect: `docs/**`, `AGENTS.md` (when methodology changes), and
  `agent-workspaces/architect/` (see `docs/architect_role_hard_stop.md`).
  May leave **pending** tasks in other role handoffs. Does **not** own
  `src/`, `CMakeLists.txt`, `scripts/`, or builds.
- Implementer: `agent-workspaces/implementer/`, `src/`, root `CMakeLists.txt`,
  and `scripts/` only when there is an architect handoff or a validated fix.
  **No** compile, flash, or host hardware validation runs (see
  `agent-workspaces/implementer/ROLE.md`).
- Tester: `agent-workspaces/tester/`, `docs/test_strategy.md`, validation
  reports, and **compile / flash / host verification** via
  `./scripts/build.sh`, `./scripts/flash.sh`, and host check scripts.
  Obey [`docs/tester_mission_hard_rule.md`](docs/tester_mission_hard_rule.md):
  FAIL/PARTIAL ⇒ numeric gates, logs, tools by failure class; **no** quick
  cheap deductions; numbers must be **actionable** toward a solution (not
  merely correct but inert).
- Shared root docs (`README.md`, `BUILD.md`, `TECHNICAL_DEFINITIONS.md`):
  every material change must cite the handoff that motivates it. Prefer
  architect ownership for normative content; tester may update
  `BUILD.md` host-validation notes when authorized by a handoff. The
  documenter may reconcile **operator-facing drift** in these files only
  when named temporary owner; contract conflicts escalate to the architect.
- Documenter (repository root, not this firmware workspace): product docs
  under `../docs/**` and `../agent-workspaces/documenter/`. See
  `../docs/documenter_role_hard_stop.md`. The documenter does **not** own
  `firmware/docs/**` normative architecture.

## Handoff Protocol

1. The architect defines the objective, acceptance criteria, and expected files
   in `agent-workspaces/architect/handoff.md`.
2. The implementer executes the **source** change and records notes (including
   suggested build/flash commands) in `agent-workspaces/implementer/handoff.md`.
3. The tester **builds, flashes, and validates** with available tests and human
   feedback in `agent-workspaces/tester/handoff.md`.
4. If there are reproducible failures, the tester documents them with **numbers,
   artifacts, and critical analysis** (see tester mission hard rule) and returns
   the work to the architect to adjust the design or criteria.
5. When tester criteria pass, the handoff is marked **CLOSED**.
6. After CLOSED behavior (or when the human asks for a drift fix), the
   **documenter** may update product operator docs. Documentation work does
   not replace tester evidence and does not CLOSE air/USB claims.

## Architecture Specification Standard

- Architectural instructions must be implementation-ready before work is handed
  to the implementer.
- The architect must define behavior, affected files, module boundaries,
  interfaces, constraints, non-goals, and validation expectations whenever they
  are relevant to the task.
- The goal is deterministic implementation: another LLM should be able to use
  the recorded architecture and produce substantially similar code without
  relying on hidden chat context.
- If a detail could reasonably lead to different code structures or behavior,
  the architect must either decide it explicitly or record it as an open
  question. The implementer must not fill architectural gaps by assumption.

## Shared Code Policy

- `src/main.c` must stay thin: board/USB init, TinyUSB callbacks for mount
  lifecycle, and the main loop (`tud_task`, blink, `audio_task`).
- Board pins and audio/PTT constants live only in `src/board_config.h`.
- USB class behavior is split: descriptors/`tusb_config`, CDC apps, UAC2 app,
  and hardware audio/PTT modules.
- Pending values must be marked with `TODO(rgnx-fw):` and must not be treated as
  final.
