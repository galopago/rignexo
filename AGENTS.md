# RIGNEXO Agent Guide — product monorepo

This repository is the **RIGNEXO** product: an isolated ham-radio USB
interface. It contains:

- [`firmware/`](firmware/) — RP2350 (default) / RP2040 TinyUSB firmware and
  the architect / implementer / tester workflow.
- [`hardware/`](hardware/) — KiCad mainboard, front/back panels, Gerbers, and
  enclosure overlay graphics.

Product-facing documentation and the **documenter** role live at this
repository root. Firmware engineering methodology remains in
[`firmware/AGENTS.md`](firmware/AGENTS.md).

All agentic development methodology documentation in this tree is maintained
in English. Operator guides are bilingual: English and Spanish. Product
documentation marks Mode 4 experimental.

## Scope

- Firmware tasks stay under `firmware/` and obey `firmware/AGENTS.md`.
- Hardware KiCad / Gerber / overlay production stays under `hardware/` unless
  a human explicitly authorizes a cross-tree change.
- The **documenter** covers the **whole product**: firmware behavior as the
  operator sees it, panel silkscreen, overlay copy, and host usage.
- Do **not** modify sibling trees from a role that does not own them.

## Roles

| Role | Home | Owns |
| --- | --- | --- |
| Architect | `firmware/` | Normative firmware architecture, engineering hard rules, implementer contracts |
| Implementer | `firmware/` | Firmware source, CMake, scripts (no compile/flash) |
| Tester | `firmware/` | Build, flash, host/hardware evidence |
| Documenter | repository root | Product docs, drift reports, operator/builder indexes |

A role switch requires an **explicit named role** from the human (*act as
documenter*, *act as architect*, *act as implementer*, *switch to tester*).
Phrases such as *go ahead and implement* or *complete the plan* are **not**
role switches.

## Documenter

The documenter writes **product documentation** and records **documentation
drift**. The documenter does **not** redefine firmware contracts, pin maps,
USB behavior, or KiCad design.

Read and obey, before any edit:

1. [`agent-workspaces/documenter/ROLE.md`](agent-workspaces/documenter/ROLE.md)
2. [`docs/documenter_role_hard_stop.md`](docs/documenter_role_hard_stop.md)
3. [`docs/documentation_truth_hard_rule.md`](docs/documentation_truth_hard_rule.md)
4. [`docs/documentation_plan.md`](docs/documentation_plan.md)
5. [`firmware/docs/measurement_evidence_hard_rule.md`](firmware/docs/measurement_evidence_hard_rule.md)

**Mission:** produce accurate, audience-separated product docs so an operator
can connect, identify, and use RIGNEXO without reading agent handoffs.

**Hard stop:** if asked to implement firmware, redesign PCB, flash hardware,
or “complete the code”, stop and redirect.

## Ownership (product docs)

- Documenter: `docs/**` at the repository root (product documentation plan,
  documenter hard rules, and later `docs/user/**`, `docs/reference/**`,
  `docs/builder/**`), repository `README.md` when that file is created under a
  documenter handoff, and `agent-workspaces/documenter/**`.
- Architect: `firmware/docs/**` normative architecture and
  `firmware/AGENTS.md` when firmware methodology changes. Shared firmware
  root docs (`firmware/README.md`, `firmware/BUILD.md`,
  `firmware/TECHNICAL_DEFINITIONS.md`) stay architect-owned for **normative**
  content. The documenter may edit those files only when a handoff names the
  documenter as temporary owner.
- Overlay production rules remain in
  [`hardware/rignexo-overlay-graphic/AGENTS.md`](hardware/rignexo-overlay-graphic/AGENTS.md).
  The documenter **reads** silkscreen and overlay copy; the documenter does
  **not** edit SVG or KiCad.

Prevent two agents from editing the same file at the same time. If a shared
file must change, the temporary owner must be named in the handoff.

## Truth sources (documenter)

Use this order. Later items never override earlier as-built facts:

1. Firmware as-built: `firmware/src/board_config.h`,
   `firmware/src/usb_descriptors.c`, `firmware/src/mode_store.*`,
   `firmware/src/main.c`.
2. Hardware silkscreen: `gr_text` on front/back/mainboard `.kicad_pcb`.
   Jack T/R/S and `JP1`–`JP4` PTT routing also use mainboard pad nets.
3. Overlay operator labels:
   `hardware/rignexo-overlay-graphic/AGENTS.md`.
4. Current firmware architecture docs under `firmware/docs/`.
5. Tester numeric evidence under `firmware/agent-workspaces/tester/`.

Stale `README.md` / `BUILD.md` prose does **not** win against code or
silkscreen.

## Workflow (firmware + docs)

```mermaid
flowchart TD
  Human[Human] --> Architect[Architect]
  Architect --> Implementer[Implementer]
  Implementer --> Tester[Tester]
  Tester -->|"CLOSED or drift"| Documenter[Documenter]
  Documenter -->|"product docs"| Human
  Documenter -->|"contract conflict"| Architect
```

Firmware FAIL still returns to the architect. The documenter updates operator
text after behavior is as-built or after the human asks for a drift fix; the
documenter does not close hardware PASS claims.

## Related

- Firmware three-role methodology: [`firmware/docs/methodology.md`](firmware/docs/methodology.md)
- Documentation backlog and phases: [`docs/documentation_plan.md`](docs/documentation_plan.md)
- Documenter handoff: [`agent-workspaces/documenter/handoff.md`](agent-workspaces/documenter/handoff.md)
