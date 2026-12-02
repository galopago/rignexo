# F0 inventory seed — APRS RX rebuild (architect)

Date: 2026-11-24  
Plan: `plan_aprs_rp2040_llm.md` § F0  
Status: **seed** — implementer/tester must complete gaps; do not start demod.

## Product / chip

| Item | Known (from tree) | Still need |
| --- | --- | --- |
| Primary board | RP2350-Zero (`board_config`, AGENTS) | Confirm flashed CHIP each session |
| Alt board | RP2040-Zero same pin map | Same |
| SDK | Pico SDK via `scripts/build.sh` | Record SDK version in session log |

## Analog / ADC path (reuse, do not assume APRS-valid)

| Item | Known | Still need |
| --- | --- | --- |
| AF in GPIO | **28** = ADC2 (`BOARD_RADIO_AUDIO_IN_GPIO`) | — |
| AF out GPIO | **2** PWM | TX keep; out of F0 RX scope |
| Mode 1 | UAC path uses same GPIO28 inject (prior product premise) | F0: treat as **driver reference**, not proof Mode 4 RX works |
| Conditioning | External circuit (hardware tree) | Document bias/ref/headphones vs discriminator from human/HW docs |
| Old Mode 4 RX | Alarm+FIFO → `dw_afsk` @ claimed 24 kHz | **Frozen** under D54 — not the rebuild target |

## Radios / truth (tester + human)

| Item | Need |
| --- | --- |
| Radio A (TX APRS) | Callsign, known AX.25 bytes or sequence, period (~30 s), freq, volume |
| Radio B (RX → Pico) | Audio tap type, squelch, volume — **one change log** |
| Oracle | How to know emission happened: second RX / Dire Wolf / known payload |
| Rule | No decode success claim without verified denominator |

## F0 accept

Written inventory + reference protocol. **No new demodulator.**
