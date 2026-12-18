# LED indicators

Reference for the RIGNEXO `MODE` and `PTT` LEDs on the back panel.

![Back panel MODE and PTT LEDs](../images/product-back.jpg)

Operator steps: [`docs/user/en/modes.md`](../user/en/modes.md),
[`docs/user/es/modes.md`](../user/es/modes.md).

Sources: back silkscreen labels `MODE` and `PTT`;
`firmware/src/board_config.h`; `firmware/docs/device_modes_architecture.md`
§ Mode LED; `firmware/src/main.c` (`ptt_force_inactive` on USB unmount).

## `PTT` LED

Follows transmit keying. Off when PTT is inactive, including USB unmount
failsafe.

## `MODE` LED

Almost always on. Mode identity is the count of short **dark** flashes,
then a longer steady-on pause.

| Dark flashes | Overlay label | Firmware mode |
| --- | --- | --- |
| 1 | `USB AUDIO + RTS PTT` | `COMPOSITE` |
| 2 | `USB AUDIO + VOX PTT` | `AUDIO_VOX` |
| 3 | `AUDIO + CAT TS-2000` | `COMPOSITE_CAT` |
| 4 | `KISS TNC (APRS 1200)` **experimental** | `APRS_TNC` |

As-built timings (`board_config.h`):

| Constant | Value |
| --- | --- |
| Quiet ON | 800 ms |
| Modes 1–3 OFF | 150 ms |
| Modes 1–3 GAP between flashes | 150 ms |
| Mode 4 baseline OFF / GAP | 150 ms / 150 ms |
| Mode 4 inter-blink tick | 300 ms |
| Mode 4 packet OFF / GAP | 250 ms / 50 ms |
| Mode 4 packet hold | 3000 ms |

Mode 4 is **experimental**. Flash **count** stays 4. After a decoded frame
with good FCS, the dark flashes lengthen (250 ms) for the hold window,
then return to 150/150. Audio amplitude alone does not lengthen the
flashes.

Look for dark dips on a steady light. A classic 50% blink is the wrong
mental model.
