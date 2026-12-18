# Connectors

Reference for RIGNEXO jack pinouts and PTT jumpers. Operator procedure:
[`connections_and_safety.md`](../user/en/connections_and_safety.md).

Sources:

- Front silkscreen: `hardware/rignexo-front/rignexo-front.kicad_pcb`
- Mainboard silkscreen and pad nets: `hardware/rignexo-mainboard/rignexo-mainboard.kicad_pcb`
  (`J1`, `J2`, `JP1`–`JP4`, `K1`, `T1`, `T2`, `RV1`, `RV2`)
- Schematic labels: `hardware/rignexo-mainboard/rignexo-mainboard.kicad_sch`
  (`SPK 2.5mm <--`, `MIC 3.5mm -->`, `ALL LINES INDEPENDENT`, `K1 CONNECTOR`)
- Back panel labels: `hardware/rignexo-back/rignexo-back.kicad_pcb`

`T` / `R` / `S` = tip / ring / sleeve. `J2` is the `2.5 mm` jack. `J1` is
the `3.5 mm` jack.

![Front panel](../images/product-front.jpg)

![Back panel](../images/product-back.jpg)

## Philosophy

`2.5 mm` `SPK` is receive audio **from the radio**. `3.5 mm` `MIC` is
transmit audio **to the radio**.

PTT is a contact between **one pin of the 2.5 mm jack** and **one pin of
the 3.5 mm jack**. Relay `K1` closes `PTT1` to `PTT2` while transmitting.

Jumpers choose those two pins:

- **Independent PTT pin** — PTT uses a contact that is not the audio return.
- **Shared PTT** — PTT uses the sleeve, together with the audio return.

## Jack pinout

Audio contacts stay the same in every jumper set. The sleeves are always
the transformer returns (`T2` for `SPK`, `T1` for `MIC`).

**`2.5 mm`** — `J2`, `SPK`, receive audio from the radio

| Contact | Always | PTT when closed |
| --- | --- | --- |
| Tip `T` | `SPK` audio (`C2`) | — |
| Ring `R` | — | `JP1` → `PTT1` |
| Sleeve `S` | `SPK` return (`T2`) | `JP2` → `PTT1` |

**`3.5 mm`** — `J1`, `MIC`, transmit audio to the radio

| Contact | Always | PTT when closed |
| --- | --- | --- |
| Tip `T` | — | `JP4` → `PTT2` |
| Ring `R` | `MIC` audio (`C1`) | — |
| Sleeve `S` | `MIC` return (`T1`) | `JP3` → `PTT2` |

Front silkscreen quotes the independent-PTT mapping:

```text
2.5 mm          3.5 mm
T: SPK          T: PTT
R: PTT          R: MIC
S: SPK          S: MIC
```

Front panel also says `See internal jumpers to route PTT signal`.

Mainboard back silkscreen also prints the shared-PTT mapping:

```text
2.5 mm          3.5 mm
T: SPK          T:
R:              R: MIC
S: SPK          S: MIC
  PTT             PTT
```

## Jumper table

`JP1`–`JP4` are open solder jumpers on the back of the mainboard.

![JP1 to JP4 on the reverse of the mainboard](../images/product-ptt-jumpers.jpg)

Close **one** jumper on the 2.5 mm side and **one** jumper on the 3.5 mm
side. Leave the other two open.

| Close | Leave open | 2.5 mm PTT pin | 3.5 mm PTT pin | Use |
| --- | --- | --- | --- | --- |
| `JP1` and `JP4` | `JP2`, `JP3` | Ring | Tip | Independent PTT pins (front-panel legend) |
| `JP2` and `JP3` | `JP1`, `JP4` | Sleeve | Sleeve | Shared PTT on the audio returns |
| `JP1` and `JP3` | `JP2`, `JP4` | Ring | Sleeve | Mixed |
| `JP2` and `JP4` | `JP1`, `JP3` | Sleeve | Tip | Mixed |

Do **not** close `JP1` and `JP2` together: that ties 2.5 mm ring to sleeve
on `PTT1`. Do **not** close `JP3` and `JP4` together: that ties 3.5 mm tip
to sleeve on `PTT2`.

Match the pair to the radio accessory jack. The solder state of a given
assembled unit is observed on `JP1`–`JP4`; this page does not treat a
photograph as the factory default.

## Radio cables

Human product rule (2026-12-18): radio-to-RIGNEXO audio cables are
straight (tip-tip, ring-ring, sleeve-sleeve). Baofeng-type and
Kenwood-type radios are the same case and use those straight cables.
Any other radio needs a cable made for that radio, plus
microphone/speaker plugs that fit it.

| Radio | Cables |
| --- | --- |
| Baofeng-type or Kenwood-type | straight `2.5 mm` + straight `3.5 mm` |
| Other | custom cable to the jack table |

Jumper pairs stay in the table above. This page does not assign a
different pair to Baofeng-type versus Kenwood-type radios.

Per-model plug drawings for “other” radios stay **OPEN**.

Unplug USB-C before opening the enclosure.

## Level pots

| Label | Side of the assembled back panel | Path |
| --- | --- | --- |
| `SPK VOL` | Same side as the `2.5 mm` `SPK` jack | Receive audio from the radio (`RV2`, ADC) |
| `MIC VOL` | Same side as the `3.5 mm` `MIC` jack | Transmit audio to the radio (`RV1`, PWM) |

## Back silkscreen

`USB-C`, `MODE`, `PTT`, `MIC VOL` (`+` / `-`), `SPK VOL` (`+` / `-`).
