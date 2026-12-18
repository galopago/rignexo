# RIGNEXO

**ISOLATED HAM RADIO INTERFACE**

RIGNEXO connects a computer to a ham radio over USB-C. The enclosure is
labeled `RIGNEXO`. Host software sees the USB name `RIGNEXO`.

The device has four boot modes. The `MODE` LED shows the active mode as
short dark flashes on a steady light:

| Dark flashes | Overlay label | What the computer sees |
| --- | --- | --- |
| 1 | `USB AUDIO + RTS PTT` | USB audio + serial; PTT on RTS |
| 2 | `USB AUDIO + VOX PTT` | USB audio only; PTT from transmit audio |
| 3 | `AUDIO + CAT TS-2000` | USB audio + serial; PTT with Kenwood TS-2000 `TX;` / `RX;` |
| 4 | `KISS TNC (APRS 1200)` **experimental** | Serial KISS TNC, 1200 baud Bell 202 |

The mode button is **internal**. Change mode with:
`INTERNAL MODE BUTTON: HOLD + PLUG USB`.

## Start here

English:

1. [Getting started](docs/user/en/getting_started.md)
2. [Connections and safety](docs/user/en/connections_and_safety.md)
3. [Modes](docs/user/en/modes.md)
4. [Software setup](docs/user/en/software_setup.md)
5. [Firmware update](docs/user/en/firmware_update.md)
6. [Troubleshooting](docs/user/en/troubleshooting.md)

Documentation index: [docs/README.md](docs/README.md)

LED reference: [LED indicators](docs/reference/led_indicators.md)

Español:

1. [Primeros pasos](docs/user/es/getting_started.md)
2. [Conexiones y seguridad](docs/user/es/connections_and_safety.md)
3. [Modos](docs/user/es/modes.md)
4. [Configuración de software](docs/user/es/software_setup.md)
5. [Actualización de firmware](docs/user/es/firmware_update.md)
6. [Resolución de problemas](docs/user/es/troubleshooting.md)

## Open items

Radio-specific cables, the internal PTT jumper table, audio lineup numbers,
isolation rating, and a product license are still **OPEN**. Mode 4 is
**experimental**. See
[`agent-workspaces/documenter/handoff.md`](agent-workspaces/documenter/handoff.md).

## For developers and agents

- Firmware build notes: [`firmware/BUILD.md`](firmware/BUILD.md)
- Firmware architecture: [`firmware/docs/architecture.md`](firmware/docs/architecture.md)
- Agent roles: [`AGENTS.md`](AGENTS.md)

There is no root `LICENSE` file in this repository yet.

---

# RIGNEXO

**ISOLATED HAM RADIO INTERFACE**

RIGNEXO conecta un computador con una radio de radioaficionado por USB-C. En
la caja se lee `RIGNEXO`. El software del host ve el nombre USB `RIGNEXO`.

El equipo tiene cuatro modos de arranque. El LED `MODE` muestra el modo
activo con destellos oscuros cortos sobre una luz fija:

| Destellos oscuros | Etiqueta del overlay | Qué ve el computador |
| --- | --- | --- |
| 1 | `USB AUDIO + RTS PTT` | Audio USB + serie; PTT por RTS |
| 2 | `USB AUDIO + VOX PTT` | Solo audio USB; PTT por el audio de transmisión |
| 3 | `AUDIO + CAT TS-2000` | Audio USB + serie; PTT con `TX;` / `RX;` Kenwood TS-2000 |
| 4 | `KISS TNC (APRS 1200)` **experimental** | TNC KISS serie, Bell 202 a 1200 baudios |

El botón de modo es **interno**. El cambio de modo es:
`INTERNAL MODE BUTTON: HOLD + PLUG USB`.

## Empiece aquí

1. [Primeros pasos](docs/user/es/getting_started.md)
2. [Conexiones y seguridad](docs/user/es/connections_and_safety.md)
3. [Modos](docs/user/es/modes.md)
4. [Configuración de software](docs/user/es/software_setup.md)
5. [Actualización de firmware](docs/user/es/firmware_update.md)
6. [Resolución de problemas](docs/user/es/troubleshooting.md)
7. [Indicadores LED](docs/reference/led_indicators.md)

Índice: [docs/README.md](docs/README.md)

Los cables por radio, la tabla de jumpers PTT, los números de niveles de
audio, el dato de aislamiento y la licencia de producto siguen **OPEN**.
El modo 4 es **experimental**.
