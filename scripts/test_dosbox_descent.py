#!/usr/bin/env python3
"""Check the gameplay timer and host log acceptance without guest media."""
from pathlib import Path
import re
import subprocess
import tempfile

from analyze_dosbox_descent import analyze

root = Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as directory:
    test = Path(directory) / "clock"
    subprocess.run(["c++", "-std=c++17", "-Wall", "-Wextra", "-Werror",
                    "-fsanitize=address,undefined", "-I", root / "amiga/dosbox/pc",
                    root / "tests/amiga/dosbox/descent_clock.cpp", "-o", test], check=True)
    subprocess.run([test], check=True)

archive = root / "amiga/records/2026-10-18/descent-performance"
for name, fps in (("low-old", 4.4666), ("s310kadapt", 7.0999), ("low-new", 8.6332)):
    log = (archive / (name + ".log")).read_text(encoding="latin1")
    assert analyze(log, legacy=True)["fps"] == fps

normal = "TIMER estimated_hz=333333333 selected_hz=333333333 calibration_us=2000000\n" + log
assert analyze(normal)["time_percent"]["cpu"] == 82.35
# Scale the timer and all recorded tick counts while preserving the workload.
fast = re.sub(r"(start|end|ticks)=([0-9a-f]{16})\b",
              lambda m: f"{m[1]}={int(m[2], 16) * 400000000 // 333333333:016x}", normal)
fast = fast.replace("333333333", "400000000")
assert analyze(fast)["fps"] == analyze(normal)["fps"]
for bad in (log, normal + normal, "LAUNCHER exit=20; owned memory released\n",
            normal.replace("rejected=0", "rejected=2"), normal.replace("exit=0", "exit=20"),
            normal.replace("bucket=4", "bucket=1"), normal.replace("witness_bad=0", "witness_bad=1"),
            normal.replace("selected_hz=333333333", "selected_hz=400000000"),
            normal + "\nJITHOT magic=484f5431 used=1 dropped=0 total=1 scoped=1\n"):
    try:
        analyze(bad)
    except ValueError:
        continue
    raise AssertionError("invalid timing accepted")
print("PASS Descent analysis, historical logs, simulated 400 MHz timer and failure gates")
