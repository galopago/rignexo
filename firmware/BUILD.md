# Build and Host Validation

## Build

The firmware uses the **TinyUSB `cdc_uac2` build system** (`family_support.cmake`) with the Pico SDK. On first build, TinyUSB is cloned into `firmware/external/tinyusb` at a **pinned commit** (not floating `master`). Run commands from this `firmware/` directory.

```bash
./scripts/build.sh
```

Default paths:

- Pico SDK: `/home/libertad/pico/pico-sdk`
- TinyUSB: `external/tinyusb` (auto-cloned under `firmware/`)
- TinyUSB git ref: `375e20090a0a60fd2d47ba6553d189e05482dfea`
- Chip: `rp2350` (board `waveshare_rp2350_zero`)
- Build dir: `build/rp2350`

Overrides:

```bash
PICO_SDK_DIR=/path/pico-sdk TINYUSB_ROOT=/path/tinyusb TINYUSB_GIT_REF=<sha> ./scripts/build.sh
CHIP=rp2040 ./scripts/build.sh
```

Output (default chip):

```text
build/rp2350/rignexo-rp2350.uf2
build/rp2350/rignexo-rp2350.elf
```

For RP2040 (`CHIP=rp2040`), artefacts go under `build/rp2040/` with board `waveshare_rp2040_zero`: `build/rp2040/rignexo-rp2040.uf2` (same stem for `.elf`, `.bin`, `.hex`, `.map`).

## Flash

```bash
./scripts/flash.sh
CHIP=rp2040 ./scripts/flash.sh
```

Uses `picotool` when available, otherwise copies the UF2 to a mounted `RP2350` / `RPI-RP2` drive.

## Firmware Behavior

Four operating modes (`src/mode_store.h`, `docs/device_modes_architecture.md`).
Host strings are **RIGNEXO** (`usb_descriptors.c`). Stack: TinyUSB plus
project GPIO/audio/TNC. Primary board **RP2350-Zero**; **RP2040-Zero** uses
the same pin map.

Product documentation marks **Mode 4 experimental**. Modes 1–3 are the
supported operator personalities.

| Mode | USB | Serial / PTT | Audio |
| --- | --- | --- | --- |
| 1 `COMPOSITE` | UAC2 + CDC, PID `0x4011` | `…-if03`; echo; RTS → GPIO **14** / **27** | 48 kHz PWM GPIO **2**, ADC GPIO **28** |
| 2 `AUDIO_VOX` | UAC2 only, PID `0x4050` | no CDC; speaker-path VOX | same audio path |
| 3 `COMPOSITE_CAT` | UAC2 + CDC, PID `0x4091` | `…-if03`; TS-2000 `TX;`/`RX;` PTT | same audio path |
| 4 `APRS_TNC` **experimental** | CDC only, PID `0x4101` | `…-if00`; KISS; modem PTT | no UAC2 |

Mode switch GPIO **15** and mode LED GPIO **0** are active at runtime
(`src/board_config.h`). Change mode only at boot: hold + plug USB.

Pin map: `src/board_config.h` / `TECHNICAL_DEFINITIONS.md`.
Operator docs: [`../docs/README.md`](../docs/README.md).

## Host: serial port

- Modes 1 and 3: `/dev/serial/by-id/usb-RIGNEXO_RIGNEXO_interface_*-if03`
- Mode 4 experimental: `/dev/serial/by-id/usb-RIGNEXO_RIGNEXO_KISS_TNC_*-if00`
- Mode 2: no serial port

Linux udev: `scripts/99-rp2350-hf.rules` (PIDs `4011`, `4091`, `4101`).

```bash
./scripts/check_serial.sh
./scripts/test_rts.sh
```

`test_rts.sh` is a mode-1 RTS helper.

## Host: audio

Modes 1–3 only:

- Playback: select **RIGNEXO interface** → PWM on GPIO **2**.
- Capture: select the same device's microphone input; audio comes from GPIO **28** ADC.
- Mode 4 has no ALSA card.
