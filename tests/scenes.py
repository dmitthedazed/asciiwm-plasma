#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Runs every scene of the wallpaper for some steps: python3 tests/scenes.py build/asciiwm-renderer"""
import math
import os
import struct
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

SCENES = sorted(p.stem for p in (Path(__file__).resolve().parent.parent / "package/contents/images").glob("*.jpg"))
SIZES = (1920, 1080), (1080, 1920), (3640, 1920), (300, 200)


def check(renderer, scene):
    p = subprocess.Popen([renderer, scene], stdin=subprocess.PIPE, stdout=subprocess.PIPE)

    def ask(command):
        p.stdin.write(command.encode() + b"\n")
        p.stdin.flush()
        head = p.stdout.read(24)
        assert len(head) == 24, f"no answer to {command}"
        columns, rows, first, count, _, _ = struct.unpack("6i", head)
        assert 0 <= first and 0 <= count <= rows - first, "rows out of range"
        cells = p.stdout.read(count * columns * 4)
        assert all(32 <= code < 127 for code in cells[3::4]), "not a printable character"
        return columns, rows, cells

    try:
        for w, h in SIZES:
            columns, rows, cells = ask(f"S {w} {h}")
            assert (columns, rows) == (math.ceil(w / 7), math.ceil(h / 12)), "wrong grid"
            assert len(cells) == columns * rows * 4, "the first picture is not whole"
            assert sum(code != 32 for code in cells[3::4]) > columns * rows * .02, "blank"
            for k in range(20):
                ask(f"P {.5 + .45 * math.sin(k / 3):.4f} {.5 + .4 * math.cos(k / 2):.4f}")
        p.stdin.close()
        assert p.wait(5) == 0, f"exit code {p.returncode}"
    except (AssertionError, BrokenPipeError, subprocess.TimeoutExpired) as error:
        p.kill()
        return f"{scene}: {error}"


def main():
    renderer = sys.argv[1]
    if renderer.endswith("-v3") and " avx2 " not in Path("/proc/cpuinfo").read_text():
        return 77
    assert SCENES, "no scenes found"
    with ThreadPoolExecutor(max(1, (os.cpu_count() or 2) // 2)) as pool:
        failures = [f for f in pool.map(lambda s: check(renderer, s), SCENES) if f]
    print(*failures, f"{len(SCENES)} scenes, {len(failures)} failed", sep="\n")
    return bool(failures)


sys.exit(main())
