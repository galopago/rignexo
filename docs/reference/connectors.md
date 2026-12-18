# Connectors

Reference for RIGNEXO jack and panel legends. Operator procedure:
[`connections_and_safety.md`](../user/en/connections_and_safety.md).

## Front silkscreen

Source: `hardware/rignexo-front/rignexo-front.kicad_pcb` `gr_text`.

**`2.5 mm`**

```text
T: SPK
R: PTT
S: SPK
```

**`3.5 mm`**

```text
T: PTT
R: MIC
S: MIC
```

Also on the front: `See internal jumpers to route PTT signal`.

`T` / `R` / `S` = tip / ring / sleeve.

Mainboard labels: `SPK 2.5 mm`, `MIC 3.5 mm`
(`hardware/rignexo-mainboard/rignexo-mainboard.kicad_pcb`).

Mainboard silkscreen also shows alternate T/R/S legends (including blank
ring positions). The **front panel** is the operator-facing legend. Internal
jumper routing selects PTT. A verified JP-to-contact table remains **OPEN**.

## Back silkscreen

Source: `hardware/rignexo-back/rignexo-back.kicad_pcb`.

`USB-C`, `MODE`, `PTT`, `MIC VOL` (`+` / `-`), `SPK VOL` (`+` / `-`).

## Internal PTT jumpers

Mainboard solder jumpers `JP1`, `JP2`, `JP3`, `JP4`. Nets include `PTT1`
and `PTT2`. Exact operator map **OPEN**.

## Radio cables

Per-transceiver cable maps are **OPEN**. Match the radio manual to the
front-panel legends. Do not copy another interface’s pinout.

Human note on tester handoff (2026-12-18): a straight cable cannot join
two boards whose input and output pins differ. Jack identity on that bench
was UNVERIFIED (no photo).
