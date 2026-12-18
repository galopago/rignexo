# RIGNEXO Documentation Plan

Product documentation plan for **RIGNEXO**, an isolated ham-radio USB
interface. This file is the documenter’s backlog and information
architecture. It is **not** the operator manual.

Methodology language: English. Future operator guides: English and Spanish.

Related:

- Root [`AGENTS.md`](../AGENTS.md)
- [`docs/documentation_truth_hard_rule.md`](documentation_truth_hard_rule.md)
- [`docs/documenter_role_hard_stop.md`](documenter_role_hard_stop.md)
- [`agent-workspaces/documenter/handoff.md`](../agent-workspaces/documenter/handoff.md)
- Overlay labels: [`hardware/rignexo-overlay-graphic/AGENTS.md`](../hardware/rignexo-overlay-graphic/AGENTS.md)

## Product snapshot (as-built pointers)

**Name / label:** `RIGNEXO` — `ISOLATED HAM RADIO INTERFACE` (front/back
silkscreen).

**What the operator uses:**

- USB-C to the host
- Front jacks (silkscreen):
  - `2.5 mm` — `T: SPK` / `R: PTT` / `S: SPK`
  - `3.5 mm` — `T: PTT` / `R: MIC` / `S: MIC`
  - `See internal jumpers to route PTT signal`
  - Full jack/PTT table, including shared-sleeve PTT: `docs/reference/connectors.md`
- Back: `USB-C`, `MODE` LED, `PTT` LED, `MIC VOL`, `SPK VOL`
- Four operating modes; internal mode button: hold + plug USB (overlay)

**Firmware personalities** (`firmware/docs/device_modes_architecture.md`,
`firmware/src/usb_descriptors.c`):

| Overlay label | Firmware mode | Host surface | PTT |
| --- | --- | --- | --- |
| `USB AUDIO + RTS PTT` | `COMPOSITE` (1) | UAC2 + CDC | RTS (or DTR if configured) |
| `USB AUDIO + VOX PTT` | `AUDIO_VOX` (2) | UAC2 only | speaker-path VOX |
| `AUDIO + CAT TS-2000` | `COMPOSITE_CAT` (3) | UAC2 + CDC | TS-2000-style `TX;` / `RX;` **PTT only** |
| `KISS TNC (APRS 1200)` | `APRS_TNC` (4) | CDC KISS only | modem TXDELAY/TXTAIL |

**USB strings as-built:** manufacturer `RIGNEXO`; product `RIGNEXO interface`
(modes 1–3 surfaces) / `RIGNEXO KISS TNC` (mode 4); audio `RIGNEXO Speakers`
/ `RIGNEXO Microphone`; CDC `RIGNEXO CDC`. VID as-built: `0xCafe`. PIDs are
TinyUSB bitmaps with VOX/CAT/TNC personality bits
(`firmware/src/usb_descriptors.c`). With `CFG_TUD_CDC=1` and
`CFG_TUD_AUDIO=1`: composite `0x4011`, VOX `0x4050`, CAT `0x4091`, TNC
`0x4101`.

**Boards:** Waveshare RP2350-Zero primary; RP2040-Zero same GPIO map
(`firmware/src/board_config.h`).

**Hardware folders:** `hardware/rignexo-mainboard/`,
`hardware/rignexo-front/`, `hardware/rignexo-back/`,
`hardware/rignexo-overlay-graphic/`. No hardware README and no exported BOM
in-tree.

## Current documentation inventory

### Product root

| Path | Status |
| --- | --- |
| `README.md` | English product index; Spanish readers get a link to `docs/user/es/README.md` |
| `docs/user/es/README.md` | Spanish documentation home |
| `LICENSE` | **Missing** — do not invent a product license |
| `AGENTS.md` | Product agent guide (this methodology set) |
| `docs/README.md` | Documentation index |
| `docs/user/**` | Operator EN+ES |
| `docs/reference/**` | USB, connectors, LED, KISS, CAT |
| `docs/builder/**` | Hardware overview |
| `docs/images/` | Real-product HEIC originals plus JPEG browser copies |
| `docs/` rules + this plan | Documenter methodology |

### Firmware operator / engineering (selected)

| Path | Role | Drift risk |
| --- | --- | --- |
| `firmware/README.md` | Product intent | Reconciled 2026-12-18 to four modes; Mode 4 experimental |
| `firmware/BUILD.md` | Build/flash/host | Reconciled 2026-12-18: GPIO 15/0 active; four USB surfaces |
| `firmware/TECHNICAL_DEFINITIONS.md` | Pins / vocabulary | Current Firmware Stage and USB definition reconciled 2026-12-18; intro still prototype-era HF wording |
| `firmware/docs/architecture.md` | Normative as-built | Architect-owned. Remaining drift: modes 1–3 USB listed as `cafe:4011`; CDC `…-if03` omits mode 4 `…-if00` |
| `firmware/docs/device_modes_architecture.md` | Four modes | Current engineering source |
| `firmware/docs/cat_ptt_mode_architecture.md` | Mode 3 | Current; operator docs must keep PTT-only honesty |
| `firmware/docs/aprs_tnc_mode_architecture.md` | Mode 4 | Engineering source; KISS port text still mentions `…-if03`; 512-byte body vs as-built 511 payload |
| `firmware/docs/mode4_pico_native_adoption.md` | D87 | Adoption record; not an operator manual |
| `firmware/docs/opentnc_kiss_rx_port_architecture.md` | Historical | Marked superseded by D87 — do not implement or document as current |
| `firmware/docs/test_strategy.md` | Tester | Uses RIGNEXO by-id (tester-owned) |
| `firmware/agent-workspaces/**` | Agents | Never publish as user docs |

### Hardware

| Path | Status |
| --- | --- |
| KiCad projects + Gerbers | Present; no operator wiring guide |
| `hardware/rignexo-overlay-graphic/AGENTS.md` | Overlay production + operator mode labels |
| Hardware README / BOM export | **Missing** |

## Analog documentation patterns (structure only)

Do not copy text from these products. Copy the **shape**:

- **Digirig:** linear getting started — USB, detect audio+serial, restore
  default system audio, radio cables, RTS PTT, optional CAT, levels,
  troubleshooting.
- **SignaLink USB:** electrical caution first, jumpers, radio connector,
  program setup, front panel, troubleshooting.
- **Masters DRA:** start-up page, LED meaning, level pots, public pinouts.
- **Mobilinkd TNC3:** overview, controls, “KISS modem not a full TNC”,
  radio cable, app setup, firmware update, troubleshooting.
- **AIOC:** what it enumerates, flash, how to use audio/COM/PTT, releases.
- **NinoTNC:** operator manual separate from builder/assembly notes.

Organization framework: **Diátaxis** (tutorial, how-to, reference,
explanation).

RIGNEXO-specific differences to keep honest:

- Mode 3 is **not** Digirig-style CAT pass-through to the radio.
- Mode 4 makes the **device** the KISS modem; modes 1–3 leave the modem on
  the host (WSJT-X, Direwolf, fldigi, …).
- Mode change is boot-time only, internal button.

## Audiences

1. **Operator** — connect, identify, choose mode, set host software, avoid
   unintended TX.
2. **Builder / assembler** — what the KiCad folders are, UF2 flash pointer,
   overlay link, jumper caution. No PCB redesign.
3. **Firmware developer** — index into existing `firmware/docs/` and
   `BUILD.md`. Documenter links; architect owns contracts.
4. **Agents** — handoffs and hard rules. Not user documentation.

## Target tree (later phases)

Landed tree (Mode 4 labeled experimental):

```text
README.md
docs/README.md
docs/user/en/getting_started.md
docs/user/es/getting_started.md
docs/user/en/modes.md
docs/user/es/modes.md
docs/user/en/connections_and_safety.md
docs/user/es/connections_and_safety.md
docs/user/en/software_setup.md
docs/user/es/software_setup.md
docs/user/en/troubleshooting.md
docs/user/es/troubleshooting.md
docs/user/en/firmware_update.md
docs/user/es/firmware_update.md
docs/reference/usb_identity.md
docs/reference/connectors.md
docs/reference/led_indicators.md
docs/reference/kiss_tnc.md
docs/reference/cat_ptt.md
docs/builder/hardware_overview.md
docs/images/README.md              # real-product photos; HEIC originals + JPEG copies
```

`firmware/docs/` remains engineering architecture. The documenter indexes and
links; the documenter does not rewrite MUST contracts.

English and Spanish operator files must stay equivalent. Silkscreen and
overlay strings stay in original English.

## Analog structure mapped to RIGNEXO pages

| Need | Diátaxis type | Target page |
| --- | --- | --- |
| First successful USB enumeration | Tutorial | `getting_started.md` |
| Change mode | How-to | `modes.md` |
| Cable radio / jumpers / pots | How-to + safety | `connections_and_safety.md` |
| Configure WSJT-X / Direwolf / KISS app | How-to | `software_setup.md` |
| Device does not TX / no audio / wrong mode | How-to | `troubleshooting.md` |
| USB names, PIDs, CDC if03 vs mode 4 if0 | Reference | `usb_identity.md` |
| Jack pin legends and PTT jumpers | Reference | `connectors.md` |
| MODE / PTT LEDs | Reference | `led_indicators.md` |
| Why four USB personalities | Explanation | short section in root README + `modes.md` links |

## Phases

### Phase 0 — done in the rules task

Inventory, analog survey, documenter role, truth sources, this plan.

### Phase 1 — operator skeleton (EN+ES)

**Landed:** root `README.md`, `docs/user/en|es/{getting_started,modes,connections_and_safety}.md`.
Only verified facts. OPEN items stay OPEN (custom cables for radios that
are not Kenwood-type or Baofeng-type, final audio millivolts). The jack
pinout and PTT jumper table are published from mainboard PCB nets.
Kenwood-type and Baofeng-type radios use straight cables (human rule
2026-12-18).

### Phase 2 — operation

**Landed:** `docs/user/en|es/{software_setup,firmware_update,troubleshooting}.md`
and `docs/reference/led_indicators.md`.

### Phase 3 — reconcile shared firmware prose

**Landed 2026-12-18.** Human request completed remaining documentation and
named Mode 4 experimental. Documenter acted as temporary owner of
`firmware/README.md`, `firmware/BUILD.md`, and
`firmware/TECHNICAL_DEFINITIONS.md`. Remaining `architecture.md` USB
lineage goes to the architect.

### Phase 4 — reference and builder

**Landed 2026-12-18.** USB identity, connectors, KISS (experimental), CAT
PTT, hardware overview, documentation index. Air RX success is published
only with CLOSED tester metrics. Mode 4 stays experimental.

## Operator-ready criterion

A human can connect USB, see the `RIGNEXO` name, read the MODE LED, cable
jacks from silkscreen, and configure PTT/audio or KISS **without** reading
agent handoffs.

## Explicit non-goals (documentation)

- Writing KiCad or overlay production instructions beyond linking existing
  overlay `AGENTS.md`.
- Creating a BOM or `LICENSE` without human-supplied content.
- Declaring Mode 4 air decode CLOSED from firmware architecture prose.
- Publishing firmware methodology as the user manual.

## Open gaps (do not invent)

See the current list in
[`agent-workspaces/documenter/handoff.md`](../agent-workspaces/documenter/handoff.md).
