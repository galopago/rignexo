# Tester procedures — `rignexo/firmware`

Reusable host/hardware procedures. Expand when validation handoffs authorize
updates. See also root `BUILD.md`.

## Build (default RP2350)

```bash
./scripts/build.sh
```

Artefact: `build/rp2350/rignexo-rp2350.uf2`

## Build RP2040

```bash
CHIP=rp2040 ./scripts/build.sh
```

Artefact: `build/rp2040/rignexo-rp2040.uf2`

## Flash

```bash
./scripts/flash.sh
# or
CHIP=rp2040 ./scripts/flash.sh
```

`flash.sh` loads `build/<chip>/rignexo-<chip>.uf2`.

## USB identity (as-built)

VID `cafe`. Manufacturer `RIGNEXO`.

| Mode | PID | Product | Host audio | CDC by-id |
| --- | --- | --- | --- | --- |
| 1 COMPOSITE | `4011` | `RIGNEXO interface` | `RIGNEXO interface` / Speakers / Microphone | `usb-RIGNEXO_RIGNEXO_interface_*-if03` |
| 2 AUDIO_VOX | `4050` | `RIGNEXO interface` | same | none |
| 3 COMPOSITE_CAT | `4091` | `RIGNEXO interface` | same | `usb-RIGNEXO_RIGNEXO_interface_*-if03` |
| 4 APRS_TNC | `4101` | `RIGNEXO KISS TNC` | none | `usb-RIGNEXO_RIGNEXO_KISS_TNC_*-if00` |

## Host serial checks

```bash
./scripts/check_serial.sh
./scripts/test_rts.sh
```

```bash
ls -l /dev/serial/by-id/usb-RIGNEXO_*
```

Mode 4 `#dbg` / KISS need DTR on the CDC port.
