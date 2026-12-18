# Troubleshooting

Checks when RIGNEXO does not enumerate, key, or pass audio/KISS as
expected. Start with USB unplugged from the radio if the transmitter keys
unexpectedly.

Related: [Software setup](software_setup.md),
[LED indicators](../../reference/led_indicators.md).

## Computer does not show `RIGNEXO`

1. Use a USB-C cable that carries data.
2. Try another USB port on the computer.
3. Read the `MODE` LED. No light and no USB device: power or cable.
4. After a firmware update, wait for the BOOTSEL drive to disappear and
   the running firmware to start ([Firmware update](firmware_update.md)).

Windows/macOS device-manager click-paths are **OPEN**.

## USB devices do not match the mode

| `MODE` flashes | Expected |
| --- | --- |
| 1 or 3 | RIGNEXO audio **and** serial |
| 2 | RIGNEXO audio only |
| 4 experimental | `RIGNEXO KISS TNC` serial only; no RIGNEXO sound card |

If the host still shows an old personality, unplug USB-C, wait, and plug
again. Mode changes apply only at boot.

## Radio keys as soon as the cable or serial port opens

1. Unplug USB-C. Disconnect the radio.
2. Read the mode.
3. Mode 1: turn off handshake / hardware flow control; PTT must be RTS
   only when the program intends to transmit.
4. Mode 2: stop all audio to the RIGNEXO playback device.
5. Mode 3: confirm the program uses CAT PTT, not RTS.
6. Check PTT jumpers and cable against
   [Connectors](../../reference/connectors.md). Do not change jumpers on a
   live radio.

## PTT LED stays off during a transmit test

1. Confirm the mode matches the program (RTS vs VOX vs CAT vs KISS).
2. Mode 1: PTT port must be the RIGNEXO serial port; handshake None.
3. Mode 2: confirm transmit audio is going to `RIGNEXO Speakers`.
4. Mode 3: rig profile TS-2000; PTT CAT; serial port is RIGNEXO.
5. Mode 4: the host must send a KISS data frame; RTS will not key PTT.
6. Confirm the radio cable PTT contact and internal jumpers.
   Kenwood-type and Baofeng-type radios use straight cables; any other
   radio needs a made-up cable
   ([Connections and safety](connections_and_safety.md)).

## No receive audio in the host program (modes 1–3)

1. Confirm mode is 1, 2, or 3. Mode 4 has no USB audio.
2. Input device: RIGNEXO capture / `RIGNEXO Microphone`.
3. Raise radio volume and `SPK VOL` modestly. Numeric targets are **OPEN**.
4. Confirm the radio cable puts receive audio on the `SPK` path.

## Host transmits but the radio hears no digital audio

1. Output device: `RIGNEXO Speakers`.
2. Restore computer default speakers so the program is not muted or routed
   elsewhere.
3. Adjust `MIC VOL` and radio mic/ACC input. Numeric targets are **OPEN**.
4. Confirm the cable puts transmit audio on the `MIC` path.

## Mode does not change

1. Unplug USB-C.
2. Hold the **internal** button, then plug USB.
3. Release after the new flash count appears.
4. A press while RIGNEXO is already running is ignored.

## Experimental Mode 4: host opens the port but shows no frames

1. Confirm four `MODE` dark flashes and product name `RIGNEXO KISS TNC`.
2. Confirm the program is set to KISS. USB audio is absent in this mode.
3. Confirm the host asserts DTR. Mode 4 CDC I/O waits on
   `tud_cdc_connected()`. Tester 2026-12-18: DTR=0 for 6 s → 0 bytes.
4. Confirm radio receive audio reaches the interface (`SPK VOL`, cable).
5. Watch whether the `MODE` dark flashes lengthen after traffic. Longer
   off-flashes mean firmware saw a frame with a good checksum. That LED
   cue is a helper beside the host frame counter.
6. Mode 4 is experimental. On-air success for your station remains
   **UNVERIFIED**.

## After a firmware update the mode looks wrong

Read the `MODE` LED and set the mode again with hold + plug USB. Mode
survival across UF2 load is **UNVERIFIED**.
