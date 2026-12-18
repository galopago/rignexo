# Agentic Methodology

The methodology divides firmware work into three independent roles. Each role
keeps its own record and only touches shared files when the handoff authorizes
it.

A fourth product role, **documenter**, lives at the repository root
([`../../AGENTS.md`](../../AGENTS.md)). The documenter writes operator /
builder product docs and drift reports. The documenter does **not** join the
firmware construction loop and does **not** own normative architecture under
`firmware/docs/`.

All agentic development methodology documentation in this firmware tree is
maintained in English.

## Measurement & Evidence Hard Rule (all roles)

**Immutable.** Read and obey
[`docs/measurement_evidence_hard_rule.md`](measurement_evidence_hard_rule.md).

- **No claim without numbers** from technical tools (device STAT/KISS dumps,
  saved logs, A/B counters, explicit build flags).
- Human ears/eyes are observations only — never a substitute for metrics.
- Forbidden: pleasing unverified answers, vibes PASS/CLOSED, proxy counters as
  success when the handoff metric is e.g. `kiss_ok` / FCS-OK.
- If unverified → label **UNVERIFIED** / **BLOCKED on measurement**; do not
  invent a comforting story.

This rule applies equally to architect, implementer, tester, and (for any
“works / air-proven” sentence) the documenter. Lazy shortcuts here caused the
demod and debug disasters; repeating them is a methodology defect.

## Role Boundary Check

Before any agent edits files or runs commands, it must ask:

1. **Is this my role's job?** Match the task to the role definitions below and
   to `AGENTS.md` ownership.
2. **Am I about to touch another role's files?** If yes, stop unless the
   handoff explicitly authorizes that file for this step.
3. **Does the human's request combine multiple roles?** If yes, execute only
   your role's part and tell the human which agent should handle the rest.
4. **Am I about to assert PASS/fail/cause without citing numbers?** If yes,
   stop and attach measurements or mark UNVERIFIED (see hard rule above).
5. **(Architect)** Am I about to hand “try X and see” as the cure for a FAIL
   without discriminating tool evidence? If yes, stop — measurement handoff
   first (`architect_science_hard_rule.md`).
6. **(Architect)** Does the implementer handoff omit the Pico compute/RAM
   budget box, or propose a catastrophic gutting while a higher ladder rung
   is open? If yes, stop — rewrite per `architect_pico_budget_hard_rule.md`.
7. **Am I unsure?** Ask the human before proceeding. Do not guess.
8. **(Documenter)** Product manuals and root documentation live outside this
   firmware three-role loop. If the task is operator docs or product drift,
   stop and redirect to *act as documenter* (`../../AGENTS.md`).
9. **(Firmware roles)** Do not rewrite root product docs or documenter hard
   rules unless a handoff names you temporary owner.

Each workspace includes a role-specific guide:

- `agent-workspaces/architect/ROLE.md`
- `agent-workspaces/implementer/ROLE.md`
- `agent-workspaces/tester/ROLE.md`
- repository `agent-workspaces/documenter/ROLE.md` (documenter)

## Roles

### Architect

Defines the problem before implementation:

- Functional requirements and constraints.
- Affected firmware modules under `src/`.
- Contracts between modules.
- Acceptance criteria.
- Hardware, pin, or power risks that require confirmation.
- Implementation-ready detail that minimizes variation between independent
  implementers.

The architect must write each architecture record so that another LLM can
implement it without hidden context and arrive at substantially similar code.
If a requirement could be interpreted in more than one reasonable way, the
architect must decide the intended structure, behavior, and validation criteria
before handoff, or leave the item explicitly blocked as an open question.

Acceptance criteria MUST name **numeric metrics and tools**. Architect prose
MUST separate **measured fact** from **hypothesis**. Do not escalate design on
unverified narrative (see Measurement & Evidence Hard Rule).

**Science rule:** Obey
[`docs/architect_science_hard_rule.md`](architect_science_hard_rule.md). The
architect is **not** a guesser. Do not hand “try X and see” construction as
the cure for a FAIL. Plans must be measured and tool-discriminated;
otherwise the next handoff is **measurement**, not speculative code.
Engineering and science — not pleasing text generation.

**Fixture rule:** Obey
[`docs/fixture_not_product_truth.md`](fixture_not_product_truth.md). Example
audio is not absolute truth; do not lock demod decisions to the example set.
Product = variable real AF + adaptability; fixtures are instruments.

**Same-discriminator bits (D66):** Obey
[`docs/same_discriminator_bits_hard_rule.md`](same_discriminator_bits_hard_rule.md).
Never validate discriminator B on bit dumps from discriminator A; re-demod
AF or take a new air dump from B.

**Role boundary:** The architect documents and hands off. The architect does
**not** implement firmware in `src/`, does **not** edit `CMakeLists.txt` or
`scripts/`, does **not** run builds or flash hardware, and does **not** write
tester validation reports. If asked to do those, stop and redirect to the
implementer or tester.

**ZERO CODE LAW:** While role = architect, **never** write or patch compilable
project inputs. Phrases like *genera el código* or *arregla el bug* still mean
**docs + pending implementer task**, not a source edit. See
[`docs/architect_role_hard_stop.md`](architect_role_hard_stop.md) § ZERO CODE LAW.

**Mission pillar:** The architect task **finishes** when architecture and
documentation files are produced (`docs/**`, `agent-workspaces/architect/**`).
*Finish the task* means complete those artifacts, not firmware. See
[`docs/architect_role_hard_stop.md`](architect_role_hard_stop.md) § Immutable
mission pillar.

**Hard stop:** Obey [`docs/architect_role_hard_stop.md`](architect_role_hard_stop.md).
Plans, todos, and phrases such as *implement the plan*, *complete all todos*,
or *generate the code* do **not** override this.

### Implementer

Turns the handoff into source changes (not a compiled/flashed proof):

- Keeps changes bounded by the received contract.
- Records implementation decisions and questions.
- Does not redefine architecture without returning the work to the architect.
- Leaves **suggested** build/flash commands for the tester in
  `implementer/handoff.md` — does **not** run them.

**Role boundary:** The implementer writes code authorized by the handoff. The
implementer does **not** redefine architecture in `docs/` without architect
ownership, does **not** run `./scripts/build.sh` / `cmake` / `ninja` / flash /
host validation, does **not** replace formal tester validation with informal
sign-off, and does **not** skip a missing or ambiguous handoff by guessing
design intent. If architecture is unclear, stop and return the work to the
architect.

### Tester

Validates against criteria and human feedback:

- Owns **compile, flash**, and host/hardware verification
  (`./scripts/build.sh`, `./scripts/flash.sh`, `check_serial.sh`,
  `test_rts.sh`, `picotool`, UF2 copy).
- Reproduces failures with concrete steps.
- Records commands, SDK/TinyUSB refs, chip/board, and hardware environment.
- Separates human observations from technical conclusions.
- Returns reproducible bugs to the architect.
- Cites **numeric** dumps/logs for every PASS/FAIL/PARTIAL; never closes on
  vibes (see Measurement & Evidence Hard Rule).
- **Mission hard rule:** on FAIL/PARTIAL, deliver **critical analysis with
  numbers and class-appropriate tools** — not cheap deductions that have
  derailed development. See
  [`docs/tester_mission_hard_rule.md`](tester_mission_hard_rule.md).

**Role boundary:** The tester validates and reports evidence. The tester does
**not** implement features or refactors in `src/`, does **not** rewrite
architecture or handoffs in `agent-workspaces/architect/`, and does **not**
change acceptance criteria. If a fix is required, return reproducible evidence
to the architect or note that the implementer must apply an authorized fix.

### Documenter (product role, repository root)

Writes RIGNEXO product documentation and records drift against as-built
firmware, silkscreen, and overlay labels.

- Owns repository `docs/**` product plan/rules and later user/reference/
  builder docs, plus `agent-workspaces/documenter/`.
- Obeys [`../../docs/documentation_truth_hard_rule.md`](../../docs/documentation_truth_hard_rule.md)
  and [`../../docs/documenter_role_hard_stop.md`](../../docs/documenter_role_hard_stop.md).
- Does **not** edit `src/`, KiCad, overlay SVG, or normative
  `firmware/docs/*architecture*.md`.
- Does **not** compile, flash, or CLOSE hardware claims.
- Operator guides, when written, are English and Spanish. Methodology stays
  English.

**Role boundary:** If asked to implement firmware or change architecture,
stop and redirect. Firmware agents do not author the operator manual unless
the human switches role to documenter.

## Workflow

```mermaid
flowchart TD
    Human["Human: objective or feedback"] --> Architect[Architect]
    Architect -->|"handoff with criteria"| Implementer[Implementer]
    Implementer -->|"firmware and notes"| Tester[Tester]
    Tester -->|"validation evidence"| Human
    Tester -->|"reproducible bugs"| Architect
    Tester -->|"CLOSED or drift"| Documenter[Documenter]
    Documenter -->|"product docs"| Human
    Documenter -->|"contract conflict"| Architect
```

## Conflict Prevention Policy

- An agent works primarily in its own folder under `agent-workspaces/`
  (firmware roles) or repository `agent-workspaces/documenter/` (documenter).
- Every agent must run the **Role Boundary Check** before starting work.
- Code changes must list expected files before work starts.
- If an unexpected file appears, update the handoff before touching it.
- If a plan or user message assigns work outside the active role, question it
  and ask the human to confirm the correct agent before continuing.
- **A plan or todo list never overrides the architect hard stop** (see
  `docs/architect_role_hard_stop.md`).
- **Completing a mixed plan as architect** means completing the documentation
  slice only; partial firmware does **not** count as task completion.
- Changes to `src/board_config.h` require confirmation against the intended
  board pin map in `TECHNICAL_DEFINITIONS.md` (or an explicit handoff
  overriding it).

## Definition Of Ready

A task is ready for the tester when:

- Source changes are complete under the handoff and suggested build/flash
  commands are noted for the tester (the implementer does not run them).
- It has implementation notes.
- It includes verifiable acceptance criteria.
- Hardware assumptions that remain provisional are marked
  `TODO(rgnx-fw):`.

The tester then builds/flashes and records whether it builds, or documents why
it could not.

A task is ready for the implementer only when the architect handoff is
implementation-ready: expected files, module contracts, behavior, constraints,
non-goals, validation steps, and unresolved questions are explicit enough to
avoid architectural inference by the implementer.
