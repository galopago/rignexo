# Enclosure Graphic Overlay Generation Guide (`rignexo-overlay-graphic`)

This document defines the conceptual rules, graphic standards, and print-production workflow for generating enclosure graphic overlays for the **RIGNEXO** product (and future revisions or variants). Follow these instructions so every overlay is accurate to the firmware/hardware, immediately intuitive for the end user, and print-ready without font issues.

## 1. Two-Part Methodology

Every overlay task has two distinct, equally important parts:

1. **Conceptual Part (Information Architecture)**: Extract verified product facts from the repository and distill them into ultra-concise, intuitive, self-explanatory copy so the user does not need internet access to understand and operate the device.
2. **Graphic Part (Print-Ready Vector Production)**: Lay out the copy inside the exact physical printable area at `1:1` millimeter scale using the master font (`B612 Bold`), and convert all text to vector curves (`<path>`) so any print shop can produce it safely.

---

## 2. Conceptual Design Rules

### 2.1 Always Verify Source of Truth in the Repository

Before writing any label, inspect the current repository state instead of relying on memory:

- **Hardware silkscreen & naming**: Check `gr_text` entries in:
  - `../rignexo-front/rignexo-front.kicad_pcb`
  - `../rignexo-back/rignexo-back.kicad_pcb`
  - `../rignexo-mainboard/rignexo-mainboard.kicad_pcb`
- **USB identity strings**: Check `../../firmware/src/usb_descriptors.c`.
- **Operating modes & user interaction**: Check:
  - `../../firmware/src/mode_store.h` and `mode_store.c`
  - `../../firmware/docs/device_modes_architecture.md`
  - `../../firmware/docs/cat_ptt_mode_architecture.md`
  - `../../firmware/docs/aprs_tnc_mode_architecture.md`
  - `../../firmware/docs/mode4_pico_native_adoption.md`

### 2.2 Mandatory Content Elements

Every enclosure overlay must communicate four things clearly:

1. **Product Name**: Exact brand/model name from hardware & USB descriptors (`RIGNEXO`).
2. **Brief Product Description**: One short line matching hardware silkscreen (`ISOLATED HAM RADIO INTERFACE`).
3. **All Operating Modes (mapped to the `MODE` LED blink count)**:
   - Mode `1` (1 OFF blink): `USB AUDIO + RTS PTT` (`COMPOSITE`: UAC2 + CDC, RTS PTT)
   - Mode `2` (2 OFF blinks): `USB AUDIO + VOX PTT` (`AUDIO_VOX`: UAC2 only, speaker VOX PTT)
   - Mode `3` (3 OFF blinks): `AUDIO + CAT TS-2000` (`COMPOSITE_CAT`: UAC2 + CDC, Kenwood TS-2000 CAT PTT)
   - Mode `4` (4 OFF blinks): `KISS TNC (APRS 1200)` (`APRS_TNC`: CDC-only 1200 baud Bell 202 AFSK KISS TNC)
4. **Mode-Switching Hint**: One short footer line stating that the mode button is **internal** (only reachable by opening the enclosure) and how to advance modes (`INTERNAL MODE BUTTON: HOLD + PLUG USB`). The `MODE` button is intentionally ignored at runtime, so the hint must not imply it can be pressed during normal operation. Keep the wording as short as possible while staying unambiguous, and keep the line inside the `2.2 mm` safe margin.

### 2.3 Copywriting Principles

- **Precise, short, and concise**: Physical space is tight (`45.0 × 40.5 mm`); every character must earn its place.
- **Intuitive without documentation**: Prefer actionable operational cues over internal enum names (e.g., write `TS-2000` instead of `COMPOSITE_CAT`, and `KISS TNC (APRS 1200)` instead of `APRS_TNC`, so the operator immediately knows what to select in WSJT-X, flrig, YAAC, or APRSdroid).
- **Language & casing**: Use **all-caps** standard amateur-radio technical English to stay consistent with the front/back PCB silkscreens.

---

## 3. Graphic & Production Standards

### 3.1 Canvas, Scale, Margins & Corner Alignment Crosses

- **Exact Printable Area**: `X = 45.0 mm`, `Y = 40.5 mm`.
- **Outer Margin (`pad = 2.0 mm`) & SVG Root Attributes (`1:1` mm scale)**:
  Add a `2.0 mm` outer margin on all sides so the 4 corner alignment crosses sit cleanly inside the page without clipping:
  ```xml
  <svg xmlns="http://www.w3.org/2000/svg"
       width="49.0mm" height="44.5mm"
       viewBox="0 0 49.0 44.5">
  ```
- **Micro Corner Alignment Crosses (`+`)**:
  Place four very small alignment crosses centered on the exact four corners of the `45.0 × 40.5 mm` printable area — `(2.0, 2.0)`, `(47.0, 2.0)`, `(2.0, 42.5)`, `(47.0, 42.5)` — to guide manual transfer (DTF, silkscreen, etc.):
  - Arm span: `1.2 mm` total (`±0.6 mm` from corner center)
  - Stroke: `stroke="#000000"`, `stroke-width="0.20"`
- **Safe Inner Margin**: Keep all text and graphic elements at least `2.0–2.2 mm` inside the `45.0 × 40.5 mm` printable area (`transform="translate(2.0, 2.0)"`).
- **No Perimeter Border Box**: Avoid drawing a frame right along the outer edge; slight alignment offsets during transfer/printing become visually obvious with tight perimeter frames. Use internal horizontal divider rules instead.

### 3.2 Typography (`B612 Bold`)

- **Master Font Reference**: `/home/libertad/Desktop/repos/misistemhil/e-overlays/e00_hil_0_masterfont` (`b612-panel-master-editable.svg` / `b612-panel-master-outlines.svg`).
- **System Font**: `B612` (`font-weight="bold"`), installed locally under `~/.local/share/fonts/airbus-fonts/` (verify availability with `fc-list | grep -i b612`).
- **Critical Inkscape Unit Rule**: Because `viewBox` user units equal millimeters (`1 unit = 1 mm`), **all `font-size` attributes MUST be unitless** (e.g., `font-size="2.45"`, NOT `font-size="2.45mm"`). Adding `mm` causes Inkscape to apply a `3.7795x` CSS-px scaling factor and breaks the layout.
- **Recommended Size Hierarchy (for `45.0 × 40.5 mm`)**:
  - Product title: `5.5–6.0`
  - Operating mode rows: `2.2–2.5`
  - Subtitle / section header / footer hint: `1.75–2.0` (do not go below `1.75` for print legibility).

### 3.3 Monochrome & Printability Rules

- **Strict Single-Color Monochrome (`#000000`) on Transparent Background**:
  - Do **not** include background `<rect>` fills.
  - Do **not** use `#FFFFFF` text on `#000000` shapes (this introduces a second ink layer in DTF/UV/silkscreen). For badges/boxes around numbers (`1`–`4`), use outlined rounded rectangles (`fill="none" stroke="#000000"`) with `#000000` digits inside.
- **Minimum Stroke Width**: Keep all visible panel graphic strokes and badge borders at `≥ 0.35 mm` (recommended `0.40–0.45 mm`) so ink/adhesive transfers cleanly in DTF, UV printing, silkscreen, or laser marking. Only the 4 micro corner alignment crosses use a thinner `0.20 mm` stroke, since they are temporary/edge alignment references.
- **Inline Section Dividers**: When a section title (`MODES (LED BLINKS)`) sits inline with a divider rule, break the rule `~1.5–2.0 mm` on both sides of the text.

---

## 4. Deliverable File Pair & Build Workflow

Always maintain a pair of SVG files for each overlay:

1. `<name>_editable.svg`: Clean hand-authored SVG with live `<text>` elements (`B612 Bold`) for easy future edits.
2. `<name>_outlines.svg`: Print-ready SVG with **100% vector `<path>` outlines** and **0 `<text>` elements**.

### Step 1: Convert Text to Curves with Inkscape

```bash
inkscape <name>_editable.svg \
  --export-text-to-path \
  --export-plain-svg \
  --export-filename=<name>_outlines.svg
```

### Step 2: Automated Verification (Mandatory)

Verify zero `<text>` tags, valid `<path>` curves, and strict monochrome output:

```bash
python3 -c "
c = open('<name>_outlines.svg').read()
assert c.count('<text') == 0, 'Found remaining <text> tags!'
assert c.count('<path') > 0, 'No <path> elements found!'
assert '#ffffff' not in c.lower(), 'Found white fill/stroke!'
print('OK:', c.count('<path'), 'paths, 0 text tags, monochrome verified')
"
```

### Step 3: Visual Inspection (Mandatory)

Render a high-DPI temporary PNG preview in `/tmp/` and inspect it visually for spacing, alignment, margins, and balance before finishing:

```bash
inkscape <name>_outlines.svg \
  --export-type=png \
  --export-dpi=600 \
  --export-background=#FFFFFF \
  --export-background-opacity=1.0 \
  --export-filename=/tmp/<name>_preview.png
```

Do **not** commit temporary `/tmp/` preview files into the repository.
