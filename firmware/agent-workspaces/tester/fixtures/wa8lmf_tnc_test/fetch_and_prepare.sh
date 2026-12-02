#!/usr/bin/env bash
# Re-download WA8LMF TNC Test CD v2 ISO and rebuild WAV + site media links.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
RAW="$ROOT/raw"
FLAC="$ROOT/tracks/flac"
WAV="$ROOT/tracks/wav"
ISO_URL="http://www.wa8lmf.net/TNCtest/TNC_Test_2.iso"
EXPECTED_SHA="28a115891ba94aa9df9fe00abfe17dde190804f2013647c118b38225fc69e09c"

mkdir -p "$RAW" "$FLAC" "$WAV"
cd "$RAW"
curl -L --fail --retry 3 --continue-at - -o TNC_Test_2.iso "$ISO_URL"
sha256sum TNC_Test_2.iso | tee TNC_Test_2.iso.sha256
GOT="$(awk '{print $1}' TNC_Test_2.iso.sha256)"
if [[ "$GOT" != "$EXPECTED_SHA" ]]; then
  echo "WARN: sha256 mismatch (got $GOT expected $EXPECTED_SHA)" >&2
fi

rm -rf "$ROOT/_iso_extract"
7z x -y "$RAW/TNC_Test_2.iso" "Audio-Tracks/*" -o"$ROOT/_iso_extract"
cp -f "$ROOT/_iso_extract/Audio-Tracks/"*.flac "$FLAC/"
rm -rf "$ROOT/_iso_extract"

convert() {
  local src="$1" dst="$2"
  echo "WAV ← $dst"
  ffmpeg -y -i "$src" -ac 1 -c:a pcm_s16le "$WAV/$dst" </dev/null
}

convert "$FLAC/01_40-Mins-Traffic -on-144.39.flac" "01_traffic_14439_flat.wav"
convert "$FLAC/02_100-Mic-E-Bursts-DE-emphasized.flac" "02_100_mice_deemph.wav"
convert "$FLAC/03_100-Mic-E-Bursts-Flat.flac" "03_100_mice_flat.wav"
convert "$FLAC/04_25-MIns-Drive-Test.flac" "04_drive_test_flat.wav"
convert "$FLAC/05_KPC3plus-CAL-tone-Flat.flac" "05_cal_flat.wav"
convert "$FLAC/06_KPC3plus-CAL-tone-DE-emphasized.flac" "06_cal_deemph.wav"
convert "$FLAC/07_KPC3plus-CAL-tone-PRE-emphasized.flac" "07_cal_preemph.wav"

echo "OK. Serve: $ROOT/serve.sh"
