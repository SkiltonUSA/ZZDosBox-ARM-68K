#!/usr/bin/env python3
"""Report completed Descent 1.4 renders from one clean diagnostic run per log."""
import argparse
import json
from pathlib import Path

BUCKETS = ("other", "cpu", "events", "capture", "grant", "copy")


def analyze(text, legacy=False):
    lines = text.splitlines()

    def records(label):
        return [dict(field.split("=", 1) for field in line.split()[1:] if "=" in field)
                for line in lines if line.startswith(label + " ")]

    def one(label, **required):
        rows = records(label)
        if len(rows) != 1 or any(rows[0].get(k) != v for k, v in required.items()):
            raise ValueError(f"missing, repeated or invalid {label}")
        return rows[0]

    if records("JITHOT"):
        raise ValueError("instrumented block counts are unsuitable for FPS comparison")
    one("LAUNCHER", exit="0;")
    if "LAUNCHER exit=0; owned memory released" not in lines:
        raise ValueError("unverified shutdown")
    one("MMU_RESTORE", register_mismatches="00000000", witness_bad="0")
    cache = one("CACHE")
    if cache["original"] != cache["restored"]:
        raise ValueError("cache was not restored")
    one("NEON", magic="4e454f31", witness="42", context_equal="1")
    jit = one("JIT", magic="4a495431", witness="1")
    if int(jit["dispatches"]) <= 0:
        raise ValueError("no JIT dispatches")
    cycles = int(one("CPU_CYCLES")["applied"])
    if legacy and not records("TIMER"):
        hz = 333333333
    else:
        hz = int(one("TIMER")["selected_hz"])
    if hz not in (333333333, 400000000):
        raise ValueError("unknown timer rate")

    clock = one("DESCENTCLOCK", magic="44434c31", rejected="0")
    start = int(clock["start"], 16)
    ticks = int(clock["end"], 16) - start
    seconds = ticks / hz
    frames = int(clock["last"]) - int(clock["first"])
    guest_ms = int(clock["sim_last"]) - int(clock["sim_first"])
    if not (start and 30 <= seconds <= 30.2 and frames > 0 and guest_ms > 0
            and int(clock["address"], 16) >= 0x100000 and int(clock["first"]) >= 2
            and int(clock["samples"]) >= 2 and cycles > 0):
        raise ValueError("invalid or incomplete 30-second sample")

    rows = records("DESCENTPROFILE")
    buckets = {int(row["bucket"]): int(row["ticks"], 16) for row in rows}
    total = sum(buckets.values())
    if (len(rows) != len(BUCKETS) or set(buckets) != set(range(len(BUCKETS)))
            or min(buckets.values()) < 0 or abs(total - ticks) > ticks * .01):
        raise ValueError("missing or inconsistent gameplay profile")
    return dict(timer_hz=hz, cycles=cycles, frames=frames, seconds=round(seconds, 6),
                fps=round(frames / seconds, 4), guest_percent=round(guest_ms / seconds / 10, 2),
                time_percent={name: round(100 * buckets[i] / total, 2)
                              for i, name in enumerate(BUCKETS)})


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--legacy-666", action="store_true",
                        help="allow historical 333333333 Hz logs without TIMER")
    parser.add_argument("logs", nargs="+", type=Path)
    args = parser.parse_args()
    results = []
    for path in args.logs:
        try:
            results.append(dict(log=str(path), **analyze(path.read_text(encoding="latin1"),
                                                        args.legacy_666)))
        except (OSError, KeyError, ValueError) as error:
            parser.error(f"{path}: {error}")
    print(json.dumps(results, indent=2))
