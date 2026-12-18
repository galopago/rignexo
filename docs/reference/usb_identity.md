# USB identity

Reference for how RIGNEXO enumerates. Sources:
`firmware/src/usb_descriptors.c`, `firmware/src/tusb_config.h`,
tester logs 2026-12-18 (`firmware/agent-workspaces/tester/live_logs/flash_rename_mode*_*.log`).

VID is **`0xCafe`** in all modes (as-built). Manufacturer string: **`RIGNEXO`**.

## Per mode

| Mode | PID | Product string | USB surface | Linux serial by-id (measured) |
| --- | --- | --- | --- | --- |
| 1 `USB AUDIO + RTS PTT` | `0x4011` | `RIGNEXO interface` | UAC2 + CDC | `usb-RIGNEXO_RIGNEXO_interface_*-if03` |
| 2 `USB AUDIO + VOX PTT` | `0x4050` | `RIGNEXO interface` | UAC2 only | no serial port |
| 3 `AUDIO + CAT TS-2000` | `0x4091` | `RIGNEXO interface` | UAC2 + CDC | `usb-RIGNEXO_RIGNEXO_interface_*-if03` |
| 4 `KISS TNC (APRS 1200)` **experimental** | `0x4101` | `RIGNEXO KISS TNC` | CDC only | `usb-RIGNEXO_RIGNEXO_KISS_TNC_*-if00` |

Audio interface strings: `RIGNEXO Speakers`, `RIGNEXO Microphone`.  
CDC interface string: `RIGNEXO CDC`.

Mode 2 tester log: `cafe:4050`, audio present, no `/dev/ttyACM*`.  
Mode 1/3: CDC data on `if03`. Mode 4: CDC data on `if00`.

ALSA card name measured as `RIGNEXO interface` in modes 1–3.

## Linux permissions

`firmware/scripts/99-rp2350-hf.rules` grants CDC access for PIDs `4011`,
`4091`, and `4101`. Mode 2 has no CDC.

Serial number in the by-id path is the board unique ID (example from tester:
`871073B8E6CFFE52`). Do not copy that serial onto another unit’s docs as if
it were universal.
