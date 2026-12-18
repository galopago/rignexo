# Modes

How to read and change the four RIGNEXO operating modes.

Related: [Getting started](getting_started.md),
[Connections and safety](connections_and_safety.md).

## Read the current mode

The `MODE` LED on the back panel stays mostly on. Count the short **dark**
flashes, then the longer steady-on pause.

![Back panel MODE and PTT LEDs](../../images/product-back.jpg)

| Dark flashes | Overlay label | Computer sees | Transmit keying |
| --- | --- | --- | --- |
| 1 | `USB AUDIO + RTS PTT` | USB audio + serial | serial RTS |
| 2 | `USB AUDIO + VOX PTT` | USB audio only | audio on the transmit path |
| 3 | `AUDIO + CAT TS-2000` | USB audio + serial | TS-2000 `TX;` / `RX;` on serial |
| 4 | `KISS TNC (APRS 1200)` **experimental** | serial KISS only | TNC modem timing |

The `PTT` LED follows transmit keying.

Mode 4 is **experimental**. After a decoded frame with a good checksum, the
dark flashes stay longer for about three seconds, then return to the normal
mode-4 pattern. Live on-air receive success for a given station remains
**UNVERIFIED**. See [KISS TNC](../../reference/kiss_tnc.md).

## Change mode

The mode button is **internal**. Overlay hint:

`INTERNAL MODE BUTTON: HOLD + PLUG USB`

![Internal mode button SW1 on the mainboard](../../images/product-mode-button.jpg)

`SW1` sits on the component side, beside the `2.5 mm` jack.

The button does not change mode while RIGNEXO is already running.

1. Unplug USB-C.
2. Open the enclosure far enough to reach the internal mode button.
3. Hold the button.
4. Plug USB-C (or otherwise power the interface) while still holding.
5. Release the button after the `MODE` LED shows the new flash count.
6. Unplug and plug again **without** holding the button to confirm the mode
   stayed.

Each hold-and-plug advances **one** step:

`USB AUDIO + RTS PTT` → `USB AUDIO + VOX PTT` → `AUDIO + CAT TS-2000` →
`KISS TNC (APRS 1200)` (experimental) → `USB AUDIO + RTS PTT` → …

The chosen mode is kept after unplug.

If stored mode data is missing or invalid, that boot starts as
`USB AUDIO + RTS PTT`.

## Choose a mode for the job

**Mode 1 — `USB AUDIO + RTS PTT`**  
Use when the host program is a sound-card modem (for example WSJT-X or
Direwolf) and keys PTT with RTS on the RIGNEXO serial port. Handshake or
hardware flow control on that serial port can key the radio unexpectedly;
leave those options off.

**Mode 2 — `USB AUDIO + VOX PTT`**  
Use when the host has USB audio and no RIGNEXO serial port. The radio is
keyed when transmit audio is present. VOX threshold and hang time are
bench settings and remain **OPEN** as published lineup numbers.

**Mode 3 — `AUDIO + CAT TS-2000`**  
Use when the host program keys PTT by selecting a TS-2000 radio
and sending `TX;` / `RX;`. RIGNEXO uses that CAT dialect for **PTT**.
Tune the real radio on its own controls. This mode is not a CAT cable to
the transceiver.

**Mode 4 — `KISS TNC (APRS 1200)` (experimental)**  
This personality is experimental. Use it only when you intend to try the
on-device KISS modem. The host program opens a KISS TNC (for example YAAC,
Xastir, APRSIS32). RIGNEXO is the 1200 baud Bell 202 modem. The host builds
the APRS/AX.25 frames. USB audio is absent in this mode. Details:
[KISS TNC](../../reference/kiss_tnc.md).
