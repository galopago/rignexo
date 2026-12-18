# KISS TNC — experimental Mode 4

Mode 4 (`KISS TNC (APRS 1200)`, firmware `APRS_TNC`) is **experimental**.
This page records as-built behavior for that experimental personality.

Sources: `firmware/src/usb_descriptors.c`, `firmware/src/board_config.h`,
`firmware/src/kiss_cdc.c`, `firmware/src/mode4_tnc/mode4_tnc.c`,
`firmware/docs/aprs_tnc_mode_architecture.md`.

## What Mode 4 is

- USB CDC KISS. Product string `RIGNEXO KISS TNC`. PID `0x4101`.
- CDC only (`ITF_NUM_CDC_TNC` = 0). USB audio is absent.
- On-device 1200 baud Bell 202: mark 1200 Hz, space 2200 Hz
  (`BOARD_AFSK_*`).
- Host builds APRS/AX.25. The device is a KISS modem.
- PTT follows modem TXDELAY / TXTAIL. RTS and CAT do not key PTT.
- Linux by-id measured 2026-12-18:
  `usb-RIGNEXO_RIGNEXO_KISS_TNC_871073B8E6CFFE52-if00`.

## Host CDC / DTR

Firmware gates Mode 4 CDC I/O on `tud_cdc_connected()` (DTR).
Tester 2026-12-18: DTR=0 listen 6 s → **0 B**; DTR=1 → `#dbg` live,
`ov=0`. Log: `firmware/agent-workspaces/tester/live_logs/flash_rename_mode4_20261218_113024.log`.
KISS host apps normally assert DTR when they open the port.

## KISS defaults (`board_config.h`)

| Parameter | Default | Unit |
| --- | --- | --- |
| TXDELAY | 30 | ×10 ms (300 ms) |
| Persist | 63 | KISS P |
| SlotTime | 10 | ×10 ms |
| TXTAIL | 5 | ×10 ms |

Host→TNC commands stored in firmware (`kiss_cdc.c`): TXDELAY, P, SlotTime,
TXTAIL, FullDuplex. Assemble buffer `KISS_FRAME_MAX` = **512** bytes
including the KISS command byte, so the stored payload is at most **511**
bytes. Device→host `kiss_cdc_send_frame` accepts payload length 1…512.
Architecture text still says “512-byte AX.25 body after unescape”; that
512-vs-511 wording is escalated to the architect.

## Evidence

| Date | What | Numbers | Limit |
| --- | --- | --- | --- |
| 2026-12-01 | G1 air soak | 2 KISS frames; `dec=2/0/0`; `ov=0` | D87 G0/R0 still listed pending |
| 2026-12-18 | Mode 4 enumerate | `cafe:4101`; by-id `…-if00`; no ALSA card | Not an air soak |
| 2026-12-18 | Cable WA8LMF T03 retest | **12/12** KISS; `dec` 12/0/0; `ov=0`; peak max 22 | Cable bench. Jack identity UNVERIFIED (no photo). Not G1 air CLOSE |

Product documentation keeps Mode 4 **experimental**. Station on-air success
for a given operator setup stays **UNVERIFIED**.

## Operator pages

- [Modes](../user/en/modes.md)
- [Software setup](../user/en/software_setup.md)
- [USB identity](usb_identity.md)
