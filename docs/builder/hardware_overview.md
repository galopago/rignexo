# Hardware overview

Index of the RIGNEXO hardware tree. This page does not replace KiCad
sources and does not authorize PCB edits.

Operator wiring: [`connectors.md`](../reference/connectors.md).

![Mainboard, component side](../images/product-board.jpg)

![Mainboard reverse with PTT solder jumpers](../images/product-board-reverse.jpg)

![Internal mode button SW1](../images/product-mode-button.jpg)

## Folders

| Path | Contents |
| --- | --- |
| `hardware/rignexo-mainboard/` | Main PCB project, local libraries, Gerbers `gerber/single` and `gerber/panel` |
| `hardware/rignexo-front/` | Front panel KiCad + Gerbers |
| `hardware/rignexo-back/` | Back panel KiCad + Gerbers |
| `hardware/rignexo-overlay-graphic/` | Enclosure overlay SVG and production rules in `AGENTS.md` |

There is no exported BOM in-tree (**OPEN**). There is no `hardware/README.md`.

## Product labels

Silkscreen: `RIGNEXO`, `ISOLATED HAM RADIO INTERFACE`.

Isolation voltage / certification: **OPEN**.

## Overlay

Follow [`hardware/rignexo-overlay-graphic/AGENTS.md`](../../hardware/rignexo-overlay-graphic/AGENTS.md).
Mode labels on the overlay still list Mode 4 as `KISS TNC (APRS 1200)`.
Product documentation marks Mode 4 **experimental**. Overlay artwork was
not changed in this documentation pass.

## Firmware images

- RP2350-Zero (primary): `firmware/build/rp2350/rignexo-rp2350.uf2`
- RP2040-Zero: `firmware/build/rp2040/rignexo-rp2040.uf2`

See [`firmware/BUILD.md`](../../firmware/BUILD.md) and
[Firmware update](../user/en/firmware_update.md).
