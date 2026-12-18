# RIGNEXO

**ISOLATED HAM RADIO INTERFACE**

RIGNEXO connects a computer to a ham radio over USB-C. Host software sees
the USB name `RIGNEXO`.

![RIGNEXO unit, back panel](docs/images/product-overview.jpg)

Documentación en español: [docs/user/es/README.md](docs/user/es/README.md)

The device has four operating modes. The `MODE` LED shows the active mode as
short dark flashes on a steady light:

| Dark flashes | Overlay label | What the computer sees |
| --- | --- | --- |
| 1 | `USB AUDIO + RTS PTT` | USB audio + serial; PTT on RTS |
| 2 | `USB AUDIO + VOX PTT` | USB audio only; PTT from transmit audio |
| 3 | `AUDIO + CAT TS-2000` | USB audio + serial; PTT with TS-2000 `TX;` / `RX;` |
| 4 | `KISS TNC (APRS 1200)` **experimental** | Serial KISS TNC, 1200 baud Bell 202 |

The mode button is **internal**. Change mode with:
`INTERNAL MODE BUTTON: HOLD + PLUG USB`.

## Start here

1. [Getting started](docs/user/en/getting_started.md)
2. [Connections and safety](docs/user/en/connections_and_safety.md)
3. [Modes](docs/user/en/modes.md)
4. [Software setup](docs/user/en/software_setup.md)
5. [Firmware update](docs/user/en/firmware_update.md)
6. [Troubleshooting](docs/user/en/troubleshooting.md)

Documentation index: [docs/README.md](docs/README.md)

LED reference: [LED indicators](docs/reference/led_indicators.md)

## Open items

Kenwood-type and Baofeng-type radios use straight audio cables. Any other
radio needs a made-up cable and matching microphone/speaker plugs; those
per-model drawings stay **OPEN**. Audio lineup numbers, isolation rating,
and a product license are still **OPEN**. The jack pinout and PTT jumper
table are in [docs/reference/connectors.md](docs/reference/connectors.md).
Mode 4 is **experimental**. See
[`agent-workspaces/documenter/handoff.md`](agent-workspaces/documenter/handoff.md).

## For developers and agents

- Firmware build notes: [`firmware/BUILD.md`](firmware/BUILD.md)
- Firmware architecture: [`firmware/docs/architecture.md`](firmware/docs/architecture.md)
- Agent roles: [`AGENTS.md`](AGENTS.md)

There is no root `LICENSE` file in this repository yet.
