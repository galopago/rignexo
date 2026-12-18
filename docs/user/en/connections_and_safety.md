# Connections and safety

How to cable RIGNEXO and what to check before the radio can transmit.

Do this after [Getting started](getting_started.md). Mode selection is in
[Modes](modes.md).

## Safety first

- Unplug USB-C before opening the enclosure to reach the internal mode
  button or the PTT jumpers.
- Confirm jumpers and cables **before** the first transmit test.
- Keep serial handshake / hardware flow control off in host programs that
  use the RIGNEXO serial port. RTS is the PTT line in mode
  `USB AUDIO + RTS PTT`.
- Mode `USB AUDIO + VOX PTT` keys the radio from transmit audio. Any sound
  the computer plays to RIGNEXO can key the radio.
- Unplugging USB releases PTT in firmware (`PTT` LED off). Still treat the
  radio as able to transmit whenever audio or PTT cabling is in place.
- The panels are labeled `ISOLATED HAM RADIO INTERFACE`. An isolation
  voltage or certification mark is **OPEN** in this documentation.
- Do not invent a radio cable from another interface’s pinout. Match your
  radio to the cable rule and jumper pair below.

## Front panel jacks

![Front panel jacks and silkscreen](../../images/product-front.jpg)

Quote from the front silkscreen:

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

Front panel also says:

`See internal jumpers to route PTT signal`

Mainboard labels identify the same connectors as `SPK 2.5 mm` and
`MIC 3.5 mm`.

One jack carries receive audio from the radio. The other carries transmit
audio to the radio. PTT is a contact between one pin of the `2.5 mm` jack
and one pin of the `3.5 mm` jack.

| Jack | Tip `T` | Ring `R` | Sleeve `S` |
| --- | --- | --- | --- |
| `2.5 mm` | `SPK` audio | PTT if `JP1` closed | `SPK` return; PTT if `JP2` closed |
| `3.5 mm` | PTT if `JP4` closed | `MIC` audio | `MIC` return; PTT if `JP3` closed |

The front legend matches independent PTT (`JP1` + `JP4`). Shared PTT on
the sleeves is `JP2` + `JP3`. Full table:
[Connectors](../../reference/connectors.md).

## Radio cables

RIGNEXO uses two audio cables: one for the `2.5 mm` `SPK` jack and one
for the `3.5 mm` `MIC` jack. Those cables are **straight**: tip to tip,
ring to ring, sleeve to sleeve.

Baofeng-type and Kenwood-type radios are the same case: they use those
straight cables. The interface is designed so those radios do not need a
special pin-swap cable. Use straight cables whose plugs fit the RIGNEXO
jacks and the radio accessory jacks.

| Radio | Cables |
| --- | --- |
| Baofeng-type or Kenwood-type | straight `2.5 mm` and straight `3.5 mm` |
| Any other radio | a cable made for that radio’s mic/speaker/PTT pinout |

If the radio is not Baofeng-type or Kenwood-type, make an appropriate
cable and also obtain the microphone/speaker plugs that fit that radio.
Map those plugs to the jack table above. Do not reuse another interface’s
cable drawing.

Set the PTT jumpers from the jack table and the radio accessory pinout.
This page does not assign a different jumper pair to Baofeng-type versus
Kenwood-type radios.

This rule is for radio-to-RIGNEXO cables. It is not a cable between two
RIGNEXO units.

![Example station hookup with two accessory cables](../../images/product-station-cables.jpg)

The photograph shows the two-jack hookup.

## Internal PTT jumpers

![Solder jumpers JP1 to JP4 on the reverse of the mainboard](../../images/product-ptt-jumpers.jpg)

The mainboard has four solder jumpers: `JP1`, `JP2`, `JP3`, `JP4`.
Read the solder state on the board. The photograph is not a factory
default map.

Close **one** jumper for the 2.5 mm jack and **one** for the 3.5 mm jack:

| Close | PTT pins | Meaning |
| --- | --- | --- |
| `JP1` + `JP4` | 2.5 mm ring and 3.5 mm tip | Independent PTT contacts (front legend) |
| `JP2` + `JP3` | both sleeves | PTT shared with the audio returns |
| `JP1` + `JP3` | 2.5 mm ring and 3.5 mm sleeve | Mixed |
| `JP2` + `JP4` | 2.5 mm sleeve and 3.5 mm tip | Mixed |

Leave the other two jumpers open. Do not close `JP1` with `JP2`, or `JP3`
with `JP4`. Opening the enclosure for jumpers uses the same unplug rule as
the mode button.

## Back panel

![Back panel labels](../../images/product-back.jpg)

| Label | Use |
| --- | --- |
| `USB-C` | Computer connection and power |
| `MODE` | Mode LED (count dark flashes) |
| `PTT` | Transmit LED |
| `MIC VOL` | Level of transmit audio from the interface toward the radio (`+` / `-`) |
| `SPK VOL` | Level of receive audio from the radio into the interface (`+` / `-`) |

Numeric start positions and target levels are **OPEN**. Begin with modest
radio volume and modest pot settings, then adjust while watching the host
program’s receive meter. Do not start with the radio speaker at maximum.

## Connect order

1. USB-C to the computer, radio still disconnected.
2. Confirm `RIGNEXO` and the `MODE` flash count.
3. Set the PTT jumpers for the radio accessory pinout.
4. Connect the radio cables for that radio type: straight cables for
   Kenwood-type or Baofeng-type radios; a made-up cable and matching
   mic/speaker plugs for any other radio.
5. Configure the host program for the active mode
   ([Software setup](software_setup.md)).
6. Make a short supervised transmit test. Watch the `PTT` LED and the radio.

## After connection

If the radio keys as soon as the cable or serial port opens, unplug USB-C,
disconnect the radio, and check mode, RTS handshake, and VOX audio path
before trying again.
