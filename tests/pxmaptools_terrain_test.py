#!/usr/bin/env python3
# Copyright (C) 2026 PrimeXT contributors
# SPDX-License-Identifier: GPL-3.0-or-later
"""Checks pxterrain: python3 tests/pxmaptools_terrain_test.py --tool build/pxmaptools/pxterrain"""
import argparse
import json
import struct
import subprocess
import tempfile
from pathlib import Path

BASE = '{\n"classname" "worldspawn"\n}\n{\n"classname" "info_player_start"\n"origin" "0 0 64"\n}\n'
SPEC = {
	"min": [-512, -512], "size": [1024, 1024], "cell": 128, "seed": 3,
	"features": [{"type": "noise", "height": 60, "scale": 400}, {"type": "crater", "at": [-128, 0], "radius": [300], "depth": 200, "height": 20},
		{"type": "flatten", "rect": [128, -128, 256, 128], "height": 0, "falloff": 100, "cells": [-512, -512, 256, 512]},
		{"type": "flatten", "rect": [256, -128, 512, 128], "height": 300, "falloff": 100, "cells": [256, -512, 512, 512]}],
	"clear": [[256, -100, -20, 512, 100, 150]], "cliffTexture": "CLIFF", "materials": [{"texture": "GROUND"}],
	"rocks": [{"texture": "STONE", "count": 5, "radius": [10, 30], "rect": [-400, -400, 0, 400]}], "sky": {},
}


def main():
	parser = argparse.ArgumentParser()
	parser.add_argument("--tool", required=True)
	tool = str(Path(parser.parse_args().tool).resolve())
	with tempfile.TemporaryDirectory() as folder:
		tmp = Path(folder)

		def run(*args, ok=True):
			result = subprocess.run([tool, *map(str, args)], capture_output=True, text=True, timeout=60)
			assert (result.returncode == 0) == ok, result.stdout + result.stderr
			return result.stderr

		def spec(name, **changes):
			(tmp / name).write_text(json.dumps({**SPEC, **changes}))
			return tmp / name

		(tmp / "base.map").write_text(BASE)
		run("build", spec("a.json"), tmp / "base.map", tmp / "one.map")
		run("build", tmp / "a.json", tmp / "base.map", tmp / "two.map")
		run("build", tmp / "a.json", tmp / "one.map", tmp / "again.map")
		one = (tmp / "one.map").read_text()
		assert one == (tmp / "two.map").read_text(), "the same description must give the same map"
		assert one == (tmp / "again.map").read_text(), "a second run must replace the landscape"
		assert one.count("info_player_start") == 1 and one.count("{\n( ") == 6 + 2 * 8 * 8 + 5
		assert "CLIFF" in one and one.count("{") == one.count("}")

		run("heights", tmp / "a.json", tmp / "h.csv")
		heights = {tuple(map(float, line.split()[:2])): float(line.split()[2]) for line in (tmp / "h.csv").read_text().splitlines()}
		assert len(heights) == 81 and heights[-128, 0] < -100 and heights[384, 0] == 300

		# a heightmap that is written and read again gives the same ground
		run("image", tmp / "a.json", tmp / "h.png")
		low, high = min(heights.values()), max(heights.values())
		run("heights", spec("b.json", base=low, clear=[], features=[{"type": "heightmap", "file": "h.png", "height": high - low}]), tmp / "h2.csv")
		for line in (tmp / "h2.csv").read_text().splitlines():
			x, y, z = map(float, line.split())
			assert abs(z - heights[x, y]) <= 1, (x, y, z, heights[x, y])

		(tmp / "t.json").write_text(json.dumps({"textures": [{"name": "stone", "size": 64, "wadSize": 32, "colors": [[20, 20, 20], [200, 180, 160]]},
			{"name": "{wire", "kind": "fence", "size": 64, "wadSize": 32, "colors": [[90, 90, 90]]}]}))
		run("textures", tmp / "t.json", tmp / "out", tmp / "t.wad", tmp / "t.mat")
		wad = (tmp / "t.wad").read_bytes()
		assert wad[:4] == b"WAD3" and struct.unpack_from("<i", wad, 4)[0] == 2
		start, size = struct.unpack_from("<ii", wad, struct.unpack_from("<i", wad, 8)[0] + 32)
		assert wad[start:start + 5] == b"{wire" and wad[start + size - 5:start + size - 2] == b"\x00\x00\xff" and 255 in wad[start + 40:start + 40 + 32 * 32]
		assert (tmp / "out" / "stone_norm.png").exists()
		assert (tmp / "out" / "stone_pbr.png").exists()
		assert not (tmp / "out" / "stone_hmap.png").exists()
		assert '"stone"' in (tmp / "t.mat").read_text()

		(tmp / "s.json").write_text(json.dumps({"size": 32, "gradient": [[-90, 0, 0, 0], [90, 0, 0, 255]]}))
		run("sky", tmp / "s.json", tmp / "env", "x")
		assert len(list((tmp / "env").glob("x*.png"))) == 6

		assert "cuts into the free box" in run("build", spec("c.json", clear=[[-512, -512, -400, 512, 512, 100]]), tmp / "base.map", tmp / "c.map", ok=False)
		assert "multiples" in run("heights", spec("d.json", min=[-500, 0]), tmp / "c.csv", ok=False)
		assert "error" in run("heights", spec("e.json", hight=5), tmp / "c.csv", ok=False)
		run("image", tmp / "missing.json", tmp / "c.png", ok=False)
	print("pxterrain: ok")


main()
