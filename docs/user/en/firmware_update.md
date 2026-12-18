# Firmware update

How to load a RIGNEXO UF2 image onto the RP2350-Zero (primary) or
RP2040-Zero module.

This page is for an operator or builder who already has a `.uf2` file.
Building from source is in [`firmware/BUILD.md`](../../../firmware/BUILD.md).

## Before you flash

1. Disconnect radio cables.
2. Unplug USB-C.
3. Note the current `MODE` flash count. Whether a UF2 load keeps the stored
   mode is **UNVERIFIED**. Mode data lives in the last flash sector
   (`firmware/src/mode_store.c`). After the update, read the `MODE` LED and
   set the mode again if needed ([Modes](modes.md)).

The panel silkscreen does not label a BOOTSEL button. That control is on
the MCU module inside the enclosure. Opening the case uses the same unplug
rule as the mode button.

![MCU module BOOT and RUN buttons on the mainboard](../../images/product-board.jpg)

The module `BOOT` and `RUN` buttons are not the mode button. The mode
button is `SW1`, beside the `2.5 mm` jack
([Modes](modes.md)).

## Image names

Use the image that matches the module:

| Module | UF2 file |
| --- | --- |
| RP2350-Zero | `rignexo-rp2350.uf2` |
| RP2040-Zero | `rignexo-rp2040.uf2` |

A tree build writes them under `firmware/build/rp2350/` or
`firmware/build/rp2040/`.

## Load the UF2

**With picotool** (from `firmware/scripts/flash.sh`):

```bash
picotool load rignexo-rp2350.uf2 -f
```

Use `rignexo-rp2040.uf2` for RP2040. `./scripts/flash.sh` defaults to
`CHIP=rp2350`; `CHIP=rp2040 ./scripts/flash.sh` selects the other image.
Those scripts expect a local firmware build.

**Without picotool:**

1. Hold the module **BOOTSEL** control.
2. Plug USB-C while holding BOOTSEL.
3. Release BOOTSEL. The computer should mount a drive named `RP2350` or
   `RPI-RP2`.
4. Copy the matching `.uf2` onto that drive.
5. Wait for the drive to disappear and RIGNEXO to start.

If no drive appears, `flash.sh` stops and asks for BOOTSEL or picotool.

Linux boot access for Raspberry Pi USB ID `2e8a` is described in
`firmware/scripts/99-pico.rules`. Installing udev rules is a host admin
task.

## After the update

1. Confirm the computer sees `RIGNEXO` again
   ([Getting started](getting_started.md)).
2. Read the `MODE` LED. Restore the intended mode if the count changed.
3. Reconnect the radio only after [Connections and safety](connections_and_safety.md).
