# RIGNEXO firmware

Firmware for the **RIGNEXO** USB ham-radio interface (RP2350-Zero primary,
RP2040-Zero same GPIO map).

Product operator docs (English / Spanish) start at the repository
[`README.md`](../README.md) and [`docs/README.md`](../docs/README.md).

**Mode 4** (`APRS_TNC` / KISS TNC) is **experimental** in product
documentation. Modes 1–3 are the supported operator personalities.

## Agentic workflow

Firmware work uses architect, implementer, and tester under
`agent-workspaces/`. Start at [AGENTS.md](AGENTS.md). Product documenter:
[`../AGENTS.md`](../AGENTS.md). As-built architecture:
[docs/architecture.md](docs/architecture.md). Methodology:
[docs/methodology.md](docs/methodology.md).

Pin and mode contracts live in `src/board_config.h`,
`src/usb_descriptors.c`, and the mode architecture docs. Architect owns
those contracts. A remaining architecture drift item: `docs/architecture.md`
still lists modes 1–3 as `cafe:4011` and a host CDC port of `…-if03` even
though mode 2 is `cafe:4050`, mode 3 is `cafe:4091`, and mode 4 CDC is
`…-if00`.

## As-built device

Four boot modes (`docs/device_modes_architecture.md`):

| Mode | Host | PTT |
| --- | --- | --- |
| 1 `COMPOSITE` | UAC2 + CDC | RTS (default) |
| 2 `AUDIO_VOX` | UAC2 only | speaker-path VOX |
| 3 `COMPOSITE_CAT` | UAC2 + CDC | Kenwood TS-2000 `TX;` / `RX;` (PTT only) |
| 4 `APRS_TNC` **experimental** | CDC KISS only | modem TXDELAY/TXTAIL |

USB strings: manufacturer `RIGNEXO`; product `RIGNEXO interface` or
`RIGNEXO KISS TNC`. VID as-built `0xCafe`. See
[`../docs/reference/usb_identity.md`](../docs/reference/usb_identity.md).

GPIO (`src/board_config.h`):

| Signal | GPIO |
| --- | --- |
| Radio audio in (ADC) | 28 |
| Radio audio out (PWM) | 2 |
| PTT relay | 14 |
| PTT LED | 27 |
| Mode switch | 15 |
| Mode LED | 0 |

Audio path (modes 1–3): 48 kHz, 16-bit, mono. UAC2 also lists 44100 Hz.

Build / flash: [BUILD.md](BUILD.md). UF2 names: `rignexo-rp2350.uf2`,
`rignexo-rp2040.uf2`.

## Open items

- Passive audio network numbers on the product hardware vs firmware notes.
- VOX bench thresholds (`BOARD_VOX_*`).
- Mode 4 on-air product CLOSE (experimental).
- Root product `LICENSE` (none in-tree).
