# CAT PTT — Mode 3

Mode 3 (`AUDIO + CAT TS-2000`, firmware `COMPOSITE_CAT`) presents USB audio
plus CDC. PTT comes from a Kenwood TS-2000-style CAT dialect.

Sources: `firmware/docs/cat_ptt_mode_architecture.md`,
`firmware/src/cdc_line_state.c`, `firmware/src/cdc_app.c`,
tester mode-3 enumerate log 2026-12-18.

## Host setup

- Rig profile: Kenwood TS-2000 (or equivalent).
- Serial: `usb-RIGNEXO_RIGNEXO_interface_*-if03` on Linux (measured).
- PID `0x4091`. Product string `RIGNEXO interface`.
- PTT method: CAT.
- Handshake: none.

## PTT verbs

Assert: `TX;`, `TX0;`, `TX1;`  
Release: `RX;`

RTS/DTR do **not** key PTT in this mode.

## Soft radio state

Firmware keeps a small RAM CAT facade so host queries get replies
(example cold start: VFO 14.074 MHz, USB, `ID019;`). Tester 2026-12-18:
`ID;` → `ID019;` (6 B); `IF;` → 38 B.

Those values stay inside RIGNEXO. They do **not** tune the real
transceiver. Set frequency and mode on the radio.

This mode is not a CAT cable to the radio.
