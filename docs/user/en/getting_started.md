# Getting started

This tutorial walks through the first USB connection to RIGNEXO. Keep the
radio unplugged until you have identified the device and read
[Connections and safety](connections_and_safety.md).

You need:

- RIGNEXO
- a USB-C cable that carries data
- a computer

## 1. Leave the radio disconnected

Do not plug radio cables into the `2.5 mm` or `3.5 mm` jacks yet. First
confirm that the computer sees RIGNEXO and that you can read the `MODE` LED.

![Front panel: 2.5 mm and 3.5 mm jacks](../../images/product-front.jpg)

## 2. Plug USB-C

Connect USB-C on the back of RIGNEXO to the computer. The interface is
USB-powered.

Watch the back panel:

![Back panel: USB-C, MODE, PTT, MIC VOL, SPK VOL](../../images/product-back.jpg)

- `MODE` LED: mostly on, with short dark flashes
- `PTT` LED: off while the radio is not keyed

Count the dark flashes, then pause (about one second of steady light), and
count again:

| Dark flashes | Mode |
| --- | --- |
| 1 | `USB AUDIO + RTS PTT` |
| 2 | `USB AUDIO + VOX PTT` |
| 3 | `AUDIO + CAT TS-2000` |
| 4 | `KISS TNC (APRS 1200)` **experimental** |

If the flash count is not what you want, follow [Modes](modes.md). The mode
button is inside the enclosure.

## 3. Identify the USB device

Look for the name `RIGNEXO` in the computer’s sound and serial device lists.

On Linux (measured 2026-12-18), serial paths look like:

- modes 1 and 3: `/dev/serial/by-id/usb-RIGNEXO_RIGNEXO_interface_*-if03`
- mode 4 (experimental): `/dev/serial/by-id/usb-RIGNEXO_RIGNEXO_KISS_TNC_*-if00`
- mode 2: no serial port

Windows, macOS, and Android path strings remain **OPEN**. USB IDs:
[USB identity](../../reference/usb_identity.md).

What you should see depends on the mode:

| Mode | USB audio named like | Serial / control |
| --- | --- | --- |
| 1 `USB AUDIO + RTS PTT` | `RIGNEXO Speakers`, `RIGNEXO Microphone` | serial port present (`RIGNEXO CDC`) |
| 2 `USB AUDIO + VOX PTT` | `RIGNEXO Speakers`, `RIGNEXO Microphone` | no serial port |
| 3 `AUDIO + CAT TS-2000` | `RIGNEXO Speakers`, `RIGNEXO Microphone` | serial port present (`RIGNEXO CDC`) |
| 4 `KISS TNC (APRS 1200)` **experimental** | no RIGNEXO USB audio | product name `RIGNEXO KISS TNC` |

If the computer makes RIGNEXO the default speakers or microphone, set the
default back to the computer’s own audio devices so unrelated sound does not
go toward the radio later.

## 4. Stop here before the radio

You have identified the mode and the USB name. Next:

1. Read [Connections and safety](connections_and_safety.md).
2. Confirm PTT jumpers and radio cables from
   [Connections and safety](connections_and_safety.md). Kenwood-type and
   Baofeng-type radios use straight cables. Any other radio needs a cable
   made for that radio and matching microphone/speaker plugs.
3. Continue with [Software setup](software_setup.md).

## What this first session does not cover

- Custom cable drawings for a radio that is not Kenwood-type or
  Baofeng-type
- Numeric `MIC VOL` / `SPK VOL` lineup
- Firmware flashing — see [Firmware update](firmware_update.md)
- Treating experimental Mode 4 as a finished on-air APRS product
