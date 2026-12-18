# Documenter Handoff

**Role:** documenter  
**Phase:** 3–4 — shared firmware prose + reference/builder  
**Status:** Remaining product documentation landed. Mode 4 marked
**experimental**. Temporary owner of `firmware/README.md`,
`firmware/BUILD.md`, and `firmware/TECHNICAL_DEFINITIONS.md` for this pass
(human: complete documentation and leave Mode 4 experimental).

Read [`ROLE.md`](ROLE.md) and
[`docs/documentation_truth_hard_rule.md`](../../docs/documentation_truth_hard_rule.md)
before the next documentation task.

## This cycle (completed)

Re-read as-built: `usb_descriptors.c`, `board_config.h`, `kiss_cdc.c`,
`cdc_line_state.c`, `cdc_app.c`, `mode4_tnc.c` DTR gate, front/back/mainboard
silkscreen, overlay labels, udev `99-rp2350-hf.rules`, tester enumerate logs
and cable T03 retest 2026-12-18, G1 2026-12-01.

Created:

- [`docs/README.md`](../../docs/README.md)
- [`docs/reference/usb_identity.md`](../../docs/reference/usb_identity.md)
- [`docs/reference/connectors.md`](../../docs/reference/connectors.md)
- [`docs/reference/kiss_tnc.md`](../../docs/reference/kiss_tnc.md)
- [`docs/reference/cat_ptt.md`](../../docs/reference/cat_ptt.md)
- [`docs/builder/hardware_overview.md`](../../docs/builder/hardware_overview.md)

Updated: root `README.md`, operator EN+ES pages, `docs/reference/led_indicators.md`,
documenter ROLE/truth/plan, product `AGENTS.md`, shared
`firmware/README.md`, `firmware/BUILD.md`, `firmware/TECHNICAL_DEFINITIONS.md`.

Did **not** edit firmware source, KiCad, overlay SVG, or
`firmware/docs/*architecture*.md`.

## Mode 4 experimental

Human directive this cycle: leave Mode 4 experimental. Overlay still prints
`KISS TNC (APRS 1200)` without that word. Product docs add **experimental**.
Cable T03 2026-12-18 **12/12** KISS is a cable bench (jack identity
UNVERIFIED). G1 2026-12-01 recorded **2** KISS frames. Station on-air
success stays **UNVERIFIED**. D87 G0/R0 remain listed pending on the tester
handoff.

## Drift re-check

| ID | Status | Note |
| --- | --- | --- |
| D-DOC-01…08 | Closed in shared README/BUILD/TECHNICAL_DEFINITIONS as-built USB/GPIO/modes | Intro of TECHNICAL_DEFINITIONS still prototype HF wording |
| D-DOC-11 | Closed for by-id names | `check_serial.sh` / `test_rts.sh` now look for RIGNEXO by-id |
| D-DOC-12 | Open | `test_rts.sh` comment still says GPIO 15 PTT and GPIO 29 LED; as-built PTT 14, TX LED 27 |
| D-DOC-13 | Closed | udev lists `4011`, `4091`, `4101` |
| D-DOC-14 | Escalate architect | `firmware/docs/architecture.md` still groups modes 1–3 as `cafe:4011` and CDC `…-if03` |
| D-DOC-15 | Escalate architect | `aprs_tnc_mode_architecture.md` KISS port still mentions `…-if03`; max body 512 vs as-built payload 511 (`KISS_FRAME_MAX` 512 includes command byte) |

## OPEN items (do not invent)

| ID | Topic | Handling |
| --- | --- | --- |
| O-DOC-01 | Radio-specific cables | OPEN |
| O-DOC-02 | PTT jumper map | OPEN |
| O-DOC-03 | Audio lineup numbers | OPEN |
| O-DOC-04 | Isolation rating | OPEN |
| O-DOC-05 | VOX thresholds | Bench `BOARD_VOX_*`; published lineup OPEN |
| O-DOC-06 | Product license | No root LICENSE |
| O-DOC-07 | BOM | Missing |
| O-DOC-08 | Mode 4 air RX | Experimental; UNVERIFIED for a given station |
| O-DOC-09 | Live USB by-id | Closed for Linux 2026-12-18 tester logs. Windows/macOS/Android OPEN |
| O-DOC-10 | Windows/macOS/Android click-paths | OPEN |
| O-DOC-11 | Mode survival across UF2 load | UNVERIFIED |
| O-DOC-12 | Linux permissions for mode 3/4 PIDs | Closed — udev file lists those PIDs |

## Escalations

- `test_rts.sh` GPIO comment → implementer (scripts)
- `firmware/docs/architecture.md` PID/if03 wording → architect
- APRS architecture `…-if03` and 512-byte body wording → architect
- Overlay Mode 4 label has no “experimental” word; overlay SVG stays
  overlay-owned

## Next documentation task (pending human)

Fill OPEN cable/jumper/level/isolation/license facts when sources exist.
Architect amends remaining architecture USB lineage. Overlay experimental
wording only if a human authorizes overlay work.
