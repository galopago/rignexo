# Connections and safety

How to cable RIGNEXO and what to check before the radio can transmit.

Do this after [Getting started](getting_started.md). Mode selection is in
[Modes](modes.md).

## Safety first

- Unplug USB-C before opening the enclosure to reach the internal mode
  button or the PTT jumpers.
- Confirm jumpers and cables **before** the first transmit test.
- Keep serial handshake / hardware flow control off in host programs that
  use the RIGNEXO serial port. RTS is the PTT line in mode
  `USB AUDIO + RTS PTT`.
- Mode `USB AUDIO + VOX PTT` keys the radio from transmit audio. Any sound
  the computer plays to RIGNEXO can key the radio.
- Unplugging USB releases PTT in firmware (`PTT` LED off). Still treat the
  radio as able to transmit whenever audio or PTT cabling is in place.
- The panels are labeled `ISOLATED HAM RADIO INTERFACE`. An isolation
  voltage or certification mark is **OPEN** in this documentation.
- Do not invent a radio cable from another interface’s pinout. Match your
  radio manual to the legends below.

## Front panel jacks

Quote from the front silkscreen:

**`2.5 mm`**

```text
T: SPK
R: PTT
S: SPK
```

**`3.5 mm`**

```text
T: PTT
R: MIC
S: MIC
```

Front panel also says:

`See internal jumpers to route PTT signal`

Mainboard labels identify the same connectors as `SPK 2.5 mm` and
`MIC 3.5 mm`.

Per-radio cable maps are **OPEN**. Use a cable that puts:

- radio receive audio toward the speaker/`SPK` path
- radio microphone / transmit audio toward the `MIC` path
- radio PTT on the PTT contact selected by the internal jumpers
- grounds as required by the radio connector

`T` / `R` / `S` are tip / ring / sleeve on the jack.

Jack legends and jumper names: [Connectors](../../reference/connectors.md).

## Internal PTT jumpers

The mainboard has four solder jumpers: `JP1`, `JP2`, `JP3`, `JP4`.
They route PTT (`PTT1` / `PTT2` nets) toward the radio connectors.

A verified operator table of “close JP*n* for jack X contact Y” is **OPEN**.
Until that table is published from the schematic and PCB, do not guess a
jumper combination. Opening the enclosure for jumpers uses the same unplug
rule as the mode button.

## Back panel

| Label | Use |
| --- | --- |
| `USB-C` | Computer connection and power |
| `MODE` | Mode LED (count dark flashes) |
| `PTT` | Transmit LED |
| `MIC VOL` | Level from radio receive audio into the interface (`+` / `-`) |
| `SPK VOL` | Level from the interface toward the radio transmit audio (`+` / `-`) |

Numeric start positions and target levels are **OPEN**. Begin with modest
radio volume and modest pot settings, then adjust while watching the host
program’s receive meter. Do not start with the radio speaker at maximum.

## Connect order

1. USB-C to the computer, radio still disconnected.
2. Confirm `RIGNEXO` and the `MODE` flash count.
3. Set jumpers only if you have a verified map for your jack wiring.
4. Connect the radio cable that matches the front-panel legends.
5. Configure the host program for the active mode
   ([Software setup](software_setup.md)).
6. Make a short supervised transmit test. Watch the `PTT` LED and the radio.

## After connection

If the radio keys as soon as the cable or serial port opens, unplug USB-C,
disconnect the radio, and check mode, RTS handshake, and VOX audio path
before trying again.
