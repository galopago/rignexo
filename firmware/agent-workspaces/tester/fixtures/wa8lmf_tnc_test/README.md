# Banco de pruebas — WA8LMF TNC Test CD

Local mirror of the de-facto APRS/TNC audio bench from
[wa8lmf.net/TNCtest](http://www.wa8lmf.net/TNCtest/) (v2.0 ISO / FLAC).

**Fixture ≠ product truth** — see `docs/fixture_not_product_truth.md`.
Do not freeze demod thresholds or “done” to these tracks alone.

## Quick start

```bash
cd agent-workspaces/tester/fixtures/wa8lmf_tnc_test
./serve.sh          # http://127.0.0.1:8765/site/
```

Host decode examples:

```bash
atest tracks/wav/03_100_mice_flat.wav      # 100 identical Mic-E, flat
atest -P E+ tracks/wav/02_100_mice_deemph.wav
```

## Layout

| Path | Content |
| --- | --- |
| `raw/TNC_Test_2.iso` | Original CD-ROM image (~243 MiB) |
| `tracks/flac/` | Lossless extracts from ISO |
| `tracks/wav/` | Mono PCM s16 @ 44.1 kHz for `atest` / playback |
| `site/` | Local catalog UI |
| `manifest.json` | Machine-readable track map + sha256 |
| `fetch_and_prepare.sh` | Re-download + rebuild WAVs |

## Warning

Do **not** transmit these tracks over the air (embedded callsigns / false iGate).

## Re-prepare

```bash
./fetch_and_prepare.sh
```
