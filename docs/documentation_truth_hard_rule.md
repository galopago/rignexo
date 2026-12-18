# Documentation Truth Hard Rule

**Applies to the documenter** and to any agent writing product-facing text
for RIGNEXO. This rule is **immutable** while documenting the product. It
outranks urgency, chat tone, and the urge to publish a complete-looking
manual from stale notes.

**Why it exists:** Shared firmware prose can lag as-built code, USB strings,
and panel silkscreen. Copying stale sentences into operator docs would ship
the wrong product. After the 2026-12-18 documentation pass, remaining
USB-lineage drift includes `firmware/docs/architecture.md` (modes 1–3 still
grouped as `cafe:4011`; host CDC still described only as `…-if03`).

## Core law

**No product claim without a named truth source.**

If a statement about modes, pins, USB identity, connectors, PTT, CAT, KISS,
LEDs, isolation, levels, cables, licenses, or “works on air” cannot cite a
file (and, for behavior claims, tester numbers when required), it is **not**
allowed as operator or builder documentation. Label it **OPEN** or
**UNVERIFIED**.

## Truth-source order

Later items never override earlier as-built facts:

1. **Firmware as-built**
   - `firmware/src/board_config.h`
   - `firmware/src/usb_descriptors.c`
   - `firmware/src/mode_store.h` / `mode_store.c`
   - `firmware/src/main.c`
2. **Hardware silkscreen and connector nets** — `gr_text` in:
   - `hardware/rignexo-front/rignexo-front.kicad_pcb`
   - `hardware/rignexo-back/rignexo-back.kicad_pcb`
   - `hardware/rignexo-mainboard/rignexo-mainboard.kicad_pcb`
   Jack T/R/S functions and `JP1`–`JP4` PTT routing also come from the
   mainboard pad nets and `hardware/rignexo-mainboard/rignexo-mainboard.kicad_sch`.
3. **Overlay operator labels** —
   `hardware/rignexo-overlay-graphic/AGENTS.md`
4. **Current firmware architecture** under `firmware/docs/` that is not
   marked superseded.
5. **Tester numeric evidence** under
   `firmware/agent-workspaces/tester/` (handoff, returns, logs).

Stale `firmware/README.md`, `firmware/BUILD.md`,
`firmware/TECHNICAL_DEFINITIONS.md`, or `firmware/docs/architecture.md`
paragraphs do **not** win against (1) or (2). Record the drift; do not copy
the stale sentence into user docs.

## Measurement inheritance

Obey
[`firmware/docs/measurement_evidence_hard_rule.md`](../firmware/docs/measurement_evidence_hard_rule.md).

- Do **not** write “works”, “fixed”, “air-proven”, or “RX validated” without
  citing tester numbers and artifact paths.
- Human ears/eyes are observations only.
- Mode 4 air RX stays **UNVERIFIED** in operator docs until tester CLOSED
  evidence exists for the path under documentation.
- Digi AF arrival on the ADC path is closed as an engineering fact
  (`firmware/docs/air_af_arrival_closed_hard_rule.md`); that does **not**
  authorize an operator claim that live KISS decode succeeds.

## ZERO SPEC LAW

The documenter **never invents**:

- modes, LED patterns, or boot behavior
- GPIO / connector pinouts beyond silkscreen, `board_config.h`, and
  mainboard jack/jumper nets
- USB VID/PID or product strings beyond `usb_descriptors.c`
- baud rates, CAT dialects, or KISS parameters
- radio-specific custom cable drawings, audio millivolts, or VOX
  thresholds. The human rule that Kenwood-type and Baofeng-type radios
  are the same case and use straight cables is a named product fact;
  other radios still need a made-up cable and matching mic/speaker plugs.
  Do not infer a jumper pair from a radio brand.
- a product license, BOM, or certification

If a fact is missing, write **OPEN** and return the question to the human or
the architect. Do not fill the gap from Digirig, SignaLink, AIOC, Mobilinkd,
or NinoTNC manuals.

## Honesty constraints (product-specific)

- **Mode 3 / `COMPOSITE_CAT`:** document TS-2000-style **PTT**
  (`TX;` / `RX;`). Product docs name the model `TS-2000` and omit the
  manufacturer brand. Do **not** document full radio CAT control, frequency
  sync, or a serial bridge to the transceiver.
- **Mode 4 / `APRS_TNC`:** document a **KISS TNC** (Bell 202, 1200 baud). The
  host application builds APRS/AX.25. Product documentation marks Mode 4
  **experimental**. Do **not** document a standalone tracker, digipeater, or
  PBBS. Air RX stays **UNVERIFIED** until tester CLOSED evidence.
- **USB identity:** manufacturer/product **strings** as-built are `RIGNEXO`
  / `RIGNEXO interface` / `RIGNEXO KISS TNC`. VID remains `0xCafe` in
  `usb_descriptors.c` until firmware changes it. Document both facts; do not
  invent a registered VID.
- **Isolation:** panels silkscreen `ISOLATED HAM RADIO INTERFACE`. Treat that
  as a product label. Do not invent isolation voltage, transformer part
  numbers, or certification marks unless they appear in hardware sources.
- **Licenses:** there is no root `LICENSE`. Do not assert a product license.
  Third-party portions already have files (`firmware/LICENSE.direwolf`,
  `firmware/LICENSE.pico_tnc`, OpenTNC license files under `firmware/src/`).

## Forbidden

- Publishing agent handoffs, STAT dumps, or architecture MUST-language as the
  operator manual.
- Mixing Diátaxis types in one file (tutorial + DSP explanation + pin table).
- Using internal enum names as the only operator labels. Prefer overlay copy:
  `USB AUDIO + RTS PTT`, `USB AUDIO + VOX PTT`, `AUDIO + CAT TS-2000`,
  `KISS TNC (APRS 1200)`.
- Copying third-party manual text.
- Declaring documentation CLOSED while known stale USB/UF2/mode claims remain
  unlisted in the documenter handoff.

## Required habit

Before any strong sentence in product docs, ask:

1. **Which truth-source file** states this?
2. **Does a newer as-built source contradict it?**
3. **Does this claim need tester numbers?**
4. If unknown → **OPEN** / **UNVERIFIED**.

## Related

- [`docs/documenter_role_hard_stop.md`](documenter_role_hard_stop.md)
- [`docs/documentation_plan.md`](documentation_plan.md)
- [`agent-workspaces/documenter/ROLE.md`](../agent-workspaces/documenter/ROLE.md)
- Root [`AGENTS.md`](../AGENTS.md)
