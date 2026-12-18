# Software setup

How to point host programs at RIGNEXO for the active mode.

Do this after [Getting started](getting_started.md),
[Connections and safety](connections_and_safety.md), and
[Modes](modes.md). LED details:
[LED indicators](../../reference/led_indicators.md).

Host click-paths for Windows, macOS, and Android remain **OPEN**. The steps
below name the settings; use your operating system’s sound and serial lists
to find `RIGNEXO`.

## Before you open a radio program

1. Confirm the `MODE` dark-flash count.
2. Confirm USB-C is connected and the radio cable matches the front-panel
   legends.
3. Keep serial handshake and hardware flow control **off**.
4. If the computer made RIGNEXO the default speakers or microphone, restore
   the computer’s own default audio devices.

USB audio (modes 1–3) is mono. Firmware timing uses **48 kHz**. The USB
audio function also lists **44100 Hz**. Prefer 48 kHz in the host program.

Look for these USB names:

| Mode | Audio | Serial |
| --- | --- | --- |
| 1 `USB AUDIO + RTS PTT` | `RIGNEXO Speakers`, `RIGNEXO Microphone` | `RIGNEXO CDC` (composite CDC data interface `if03` in firmware docs) |
| 2 `USB AUDIO + VOX PTT` | `RIGNEXO Speakers`, `RIGNEXO Microphone` | none |
| 3 `AUDIO + CAT TS-2000` | `RIGNEXO Speakers`, `RIGNEXO Microphone` | `RIGNEXO CDC` |
| 4 `KISS TNC (APRS 1200)` **experimental** | none | product `RIGNEXO KISS TNC` (CDC starts at interface 0) |

Linux serial paths measured 2026-12-18
([USB identity](../../reference/usb_identity.md)):

- modes 1 and 3: `/dev/serial/by-id/usb-RIGNEXO_RIGNEXO_interface_*-if03`
- mode 4: `/dev/serial/by-id/usb-RIGNEXO_RIGNEXO_KISS_TNC_*-if00`

Windows, macOS, and Android path strings remain **OPEN**.

On Linux, a serial port may need `dialout` membership or a udev rule. The
in-tree file `firmware/scripts/99-rp2350-hf.rules` matches USB `cafe:4011`,
`cafe:4091`, and `cafe:4101`. Mode 2 has no CDC.

USB CDC baud-rate menus are often ignored by the device. Mode 1 bench tools
in this repository open the port at 115200.

## Mode 1 — `USB AUDIO + RTS PTT`

Use a sound-card program such as WSJT-X, fldigi, or Direwolf.

1. Audio input: `RIGNEXO Microphone` (or the RIGNEXO capture device).
2. Audio output: `RIGNEXO Speakers` (or the RIGNEXO playback device).
3. Channel: mono / left if the program asks.
4. PTT method: **RTS**.
5. PTT port: the RIGNEXO serial port.
6. Handshake: **None**.
7. Tune the radio on its own controls.
8. Use the program’s PTT test. The back-panel `PTT` LED should light during
   the test.

Mode 1 serial data is echoed by firmware (bench check). Radio programs
should still use the port for RTS PTT, not as a CAT link to the transceiver.

## Mode 2 — `USB AUDIO + VOX PTT`

There is no RIGNEXO serial port in this mode.

1. Select RIGNEXO USB audio in and out, same as mode 1.
2. Set host PTT to VOX / disabled serial PTT, matching the program.
3. Transmit audio from the computer keys RIGNEXO. Keep other computer
   sounds off the RIGNEXO playback device.
4. VOX threshold and hang time are firmware bench values
   (`BOARD_VOX_*`). Published lineup numbers are **OPEN**.

## Mode 3 — `AUDIO + CAT TS-2000`

1. Select RIGNEXO USB audio in and out.
2. In the host program, choose rig **Kenwood TS-2000** (or the program’s
   equivalent TS-2000 CAT profile).
3. CAT serial port: the RIGNEXO serial port.
4. PTT method: **CAT**.
5. Handshake: **None**.
6. Tune **the real radio** on its own controls.

RIGNEXO answers a small Kenwood CAT set so the host can key PTT with
`TX;` / `TX0;` / `TX1;` and `RX;`. After power-up, host queries start from
a stored default profile (VFO 14.074 MHz, USB). Those CAT values live in
RIGNEXO RAM. They stay inside the interface; set frequency on the radio.

RTS on the serial port leaves PTT idle in this mode.
Reference: [CAT PTT](../../reference/cat_ptt.md).

## Mode 4 — `KISS TNC (APRS 1200)` (experimental)

Mode 4 is experimental. Modes 1–3 are the supported daily personalities.

1. Leave RIGNEXO unselected as a sound card. USB audio is absent.
2. Open the RIGNEXO serial port as a **KISS** TNC (YAAC, Xastir, APRSIS32,
   Linux AX.25 `kissattach`, and similar). The host app should assert DTR
   when it opens the port. Firmware Mode 4 CDC I/O waits for that connected
   state (`tud_cdc_connected()`).
3. Leave host PTT unused. RIGNEXO keys PTT from modem TXDELAY / TXTAIL.
4. Firmware defaults: TXDELAY 30 (×10 ms), persist 63, SlotTime 10,
   TXTAIL 5. The host may send standard KISS parameter commands.
5. Over-air format is 1200 baud Bell 202 (mark 1200 Hz, space 2200 Hz).

The host builds APRS/AX.25. RIGNEXO is the modem.
Reference: [KISS TNC](../../reference/kiss_tnc.md).

On-air receive success for your station stays **UNVERIFIED**. Tester
numbers on record: G1 air 2026-12-01 **2** KISS frames; cable T03
2026-12-18 **12/12** KISS (cable bench, jack identity UNVERIFIED, not an
air CLOSE). Use your program’s frame counter.

## After setup

Make a short supervised receive check, then a short supervised transmit
check. Watch the `PTT` LED and the radio. If the radio keys as soon as the
port opens, see [Troubleshooting](troubleshooting.md).
