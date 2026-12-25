#!/usr/bin/env python3
# Copyright (C) 2026 PrimeXT contributors
# SPDX-License-Identifier: GPL-3.0-or-later
"""Checks pxmap2mdl with the example building:
python3 tests/pxmaptools_model_test.py --tool build/pxmaptools/pxmap2mdl --compiler <devkit>/pxstudiomdl"""
import argparse, math, shutil, subprocess, sys, tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
EXAMPLE = ROOT / "game_dir/devkit/example_maps/map2mdl/shed.map"


def triangles(path):
    lines = path.read_text().split("triangles\n")[1].split("\n")
    out = []
    for i in range(0, len(lines) - 4, 4):
        out.append((lines[i], [tuple(map(float, l.split()[1:])) for l in lines[i + 1:i + 4]]))
    return out


def area(t):
    (a, b, c) = (v[:3] for v in t[1])
    u, v = [b[i] - a[i] for i in range(3)], [c[i] - a[i] for i in range(3)]
    n = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
    return math.sqrt(sum(x * x for x in n)) / 2, n


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--tool", type=Path, required=True)
    parser.add_argument("--compiler", type=Path, required=True)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as folder:
        tmp = Path(folder)
        (tmp / "game").mkdir()
        shutil.copy(ROOT / "game_dir/coldstart.wad", tmp / "game")

        def run(source, *more):
            return subprocess.run([args.tool.resolve(), source, "--game", tmp / "game", "--compiler", args.compiler.resolve(), *map(str, more)], capture_output=True, text=True, timeout=60)

        shutil.copy(EXAMPLE, tmp / "shed.map")
        result = run(tmp / "shed.map", "--origin", "0 0 0", "--keep", tmp / "a")
        assert result.returncode == 0, result.stdout + result.stderr
        assert (tmp / "game/models/shed.mdl").read_bytes()[:4] == b"IDST"
        run(tmp / "shed.map", "--origin", "0 0 0", "--keep", tmp / "b")
        assert (tmp / "a/mesh.smd").read_text() == (tmp / "b/mesh.smd").read_text(), "not deterministic"

        shown, contact = triangles(tmp / "a/mesh.smd"), triangles(tmp / "a/collision.smd")
        for t in shown + contact:
            size, n = area(t)
            assert size > 0.005, f"empty triangle {t}"
            for v in t[1]:
                assert abs(math.hypot(*v[3:6]) - 1) < 1e-3, "normal is not of unit length"
                assert sum(p * q for p, q in zip(n, v[3:6])) > 0, "normal against the winding"
        # nothing longer than the grid of 128 units
        assert max(abs(a[1][i][k] - a[1][j][k]) for a in shown for i in range(3) for j in range(3) for k in range(3)) < 128.1
        # the curtain is visible, but nothing touches it
        assert any(t[0] == "cs_green.png" for t in shown) and not any(t[0] == "cs_green.png" for t in contact)
        # the ramp over the steps is not visible, but solid: only it has this slope
        slope = lambda t: abs(area(t)[1][2] / (2 * area(t)[0]) - 248 / math.hypot(248, 136)) < 1e-3 and all(192 - 0.1 < v[1] < 256.1 for v in t[1])
        assert any(map(slope, contact)) and not any(map(slope, shown))
        # the inner floor lies on the ground plate: 224 x 160 inside, 64 x 16 in the door, the crate covers 48 x 38
        floor = sum(area(t)[0] for t in shown if t[0] == "cs_planks.png" and all(abs(v[2] - 8) < 0.01 for v in t[1]) and area(t)[1][2] > 0)
        assert abs(floor - (224 * 160 + 64 * 16)) < 1 + 48 * 38, floor

        prefab = (tmp / "shed_prefab.map").read_text()
        assert all(word in prefab for word in ("env_static", "env_cubemap", '"128 96 72"', '"spawnflags" "1"')), prefab

        # only one part, and messages for mistakes
        assert run(tmp / "shed.map", "--name", "arch", "--only", "func_wall").returncode == 0
        for options, words in ((("--only", "nothing"), "no visible faces"), (("--name", "a b"), "no good name"), (("--box", "1 2"), "6 numbers"), (("--what",), "unknown option")):
            failed = run(tmp / "shed.map", *options)
            assert failed.returncode == 1 and words in failed.stderr, failed.stderr
        (tmp / "broken.map").write_text('{ "classname" "worldspawn" { ( 0 0 0 )')
        assert "error:" in run(tmp / "broken.map").stderr
    print("pxmap2mdl: ok")


if __name__ == "__main__":
    main()
