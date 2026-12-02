#!/usr/bin/env python3
"""
RXPLAN_AIRREC1B host soak — reader-before-ARM, incremental file write.

Instrument PASS (exit 0) only if:
  BEGIN ∧ complete END ∧ adc_overruns=0 ∧ airrec_drop=0 ∧ |n-expect|≤264
"""

from __future__ import annotations

import argparse
import json
import re
import sys
import threading
import time
from datetime import datetime, timezone
from pathlib import Path

try:
    import serial
except ImportError:
    print("need pyserial: pip install pyserial", file=sys.stderr)
    sys.exit(2)


BEGIN_RE = re.compile(
    rb"RGNX AIRREC BEGIN id=(\S+) fs_hz=(\d+) format=(\S+) "
    rb"samples_expect=(\d+)(?: ring_blocks=(\d+))?\r?\n"
)
END_RE = re.compile(
    rb"RGNX AIRREC END samples=(\d+) adc_overruns=(\d+) airrec_drop=(\d+) "
    rb"fs_hz_meas=(\d+) duration_ms=(\d+)(?: ring_hwm=(\d+))?"
    rb"(?: samples_pushed=(\d+))?\r?\n"
)
ABORT_RE = re.compile(rb"RGNX AIRREC ABORT\r?\n")


def main() -> int:
    ap = argparse.ArgumentParser(description="AIRREC1B lossless soak")
    ap.add_argument("port", help="CDC device (Mode4 TNC)")
    ap.add_argument("--seconds", type=int, default=120)
    ap.add_argument(
        "--drain-margin",
        type=int,
        default=30,
        help="extra seconds after record window for late END (D72 ≥30)",
    )
    ap.add_argument(
        "--out-dir",
        type=Path,
        default=Path("agent-workspaces/tester/live_logs"),
    )
    ap.add_argument("--baud", type=int, default=115200)
    args = ap.parse_args()

    args.out_dir.mkdir(parents=True, exist_ok=True)
    ts = datetime.now(timezone.utc).strftime("%Y%m%d_%H%M%S")
    raw_path = args.out_dir / f"airrec_{ts}.u16"
    man_path = args.out_dir / f"airrec_{ts}_manifest.json"

    ser = serial.Serial(args.port, args.baud, timeout=0.05)
    ser.reset_input_buffer()
    time.sleep(0.05)
    while ser.in_waiting:
        ser.read(ser.in_waiting)

    buf = bytearray()
    begin = None
    end = None
    aborted = False
    err = None
    done = threading.Event()
    bytes_written = 0
    # Hold a small tail so END/ABORT can match across chunk boundaries.
    TAIL = 512

    out_f = raw_path.open("wb")

    def flush_pcm(data: bytes) -> None:
        nonlocal bytes_written
        if not data:
            return
        out_f.write(data)
        bytes_written += len(data)

    def reader() -> None:
        nonlocal begin, end, aborted, err
        try:
            while not done.is_set() or ser.in_waiting:
                chunk = ser.read(65536)
                if not chunk:
                    if end is not None or aborted:
                        break
                    continue
                buf.extend(chunk)

                if begin is None:
                    m = BEGIN_RE.search(buf)
                    if not m:
                        if len(buf) > 8192:
                            del buf[:-TAIL]
                        continue
                    begin = {
                        "id": m.group(1).decode(),
                        "fs_hz": int(m.group(2)),
                        "format": m.group(3).decode(),
                        "samples_expect": int(m.group(4)),
                        "ring_blocks": int(m.group(5)) if m.group(5) else None,
                    }
                    del buf[: m.end()]

                while True:
                    m_end = END_RE.search(buf)
                    m_abort = ABORT_RE.search(buf)
                    # Prefer whichever marker appears first.
                    pick = None
                    kind = None
                    if m_end and m_abort:
                        if m_end.start() <= m_abort.start():
                            pick, kind = m_end, "end"
                        else:
                            pick, kind = m_abort, "abort"
                    elif m_end:
                        pick, kind = m_end, "end"
                    elif m_abort:
                        pick, kind = m_abort, "abort"

                    if pick is not None:
                        flush_pcm(bytes(buf[: pick.start()]))
                        if kind == "end":
                            end = {
                                "samples": int(pick.group(1)),
                                "adc_overruns": int(pick.group(2)),
                                "airrec_drop": int(pick.group(3)),
                                "fs_hz_meas": int(pick.group(4)),
                                "duration_ms": int(pick.group(5)),
                                "ring_hwm": int(pick.group(6))
                                if pick.group(6)
                                else None,
                                "samples_pushed": int(pick.group(7))
                                if pick.group(7)
                                else None,
                            }
                        else:
                            aborted = True
                        del buf[: pick.end()]
                        done.set()
                        return

                    # Incremental disk write — never hold full PCM in RAM.
                    if len(buf) > TAIL:
                        flush_pcm(bytes(buf[:-TAIL]))
                        del buf[:-TAIL]
                    break
        except Exception as exc:  # noqa: BLE001
            err = exc
            done.set()

    th = threading.Thread(target=reader, name="airrec-reader", daemon=True)
    th.start()
    time.sleep(0.05)
    ser.write(f"RGNX AIRREC ARM {args.seconds}\n".encode())
    ser.flush()

    # Wall budget: record window + drain_margin (D72).
    timeout_s = args.seconds + max(args.drain_margin, 30)
    if not done.wait(timeout_s):
        ser.write(b"RGNX AIRREC STOP\n")
        ser.flush()
        done.wait(max(args.drain_margin, 15))

    th.join(timeout=5)
    # Flush any leftover PCM (should be empty if END matched).
    if begin is not None and end is None and not aborted and buf:
        flush_pcm(bytes(buf))
        buf.clear()
    out_f.close()
    ser.close()

    if err is not None:
        print(f"reader_error={err}", file=sys.stderr)
        return 1
    if aborted and end is None:
        print("FAIL got ABORT without END", file=sys.stderr)
        return 1
    if begin is None or end is None:
        print("FAIL missing BEGIN/END", file=sys.stderr)
        return 1

    # Truncate odd trailing byte if any.
    if bytes_written % 2:
        with raw_path.open("r+b") as f:
            f.truncate(bytes_written - 1)
        bytes_written -= 1

    n_samples = bytes_written // 2
    expect = begin["samples_expect"]
    delta = abs(n_samples - expect)
    ov = end["adc_overruns"]
    drop = end["airrec_drop"]
    ring_hwm = end.get("ring_hwm")
    ring_blocks = begin.get("ring_blocks")
    ok = ov == 0 and drop == 0 and delta <= 264

    manifest = {
        "id": "RXPLAN_AIRREC1B",
        "port": args.port,
        "seconds_cmd": args.seconds,
        "drain_margin_s": args.drain_margin,
        "begin": begin,
        "end": end,
        "file": str(raw_path),
        "bytes": bytes_written,
        "samples_file": n_samples,
        "samples_expect": expect,
        "sample_delta": delta,
        "adc_overruns": ov,
        "airrec_drop": drop,
        "ring_hwm": ring_hwm,
        "ring_blocks": ring_blocks,
        "fs_hz": begin["fs_hz"],
        "fs_hz_meas": end["fs_hz_meas"],
        "duration_ms": end["duration_ms"],
        "instrument_pass": ok,
        "note": "raw u12 in u16 LE; incremental host write (D72)",
    }
    man_path.write_text(json.dumps(manifest, indent=2) + "\n")

    print(f"file={raw_path}")
    print(f"manifest={man_path}")
    print(
        f"samples_file={n_samples} expect={expect} delta={delta} "
        f"adc_overruns={ov} airrec_drop={drop} fs_hz_meas={end['fs_hz_meas']} "
        f"ring_hwm={ring_hwm} ring_blocks={ring_blocks}"
    )
    print(f"instrument_pass={'YES' if ok else 'NO'}")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
