#!/usr/bin/env python3
# Copyright (C) 2026 PrimeXT contributors
# SPDX-License-Identifier: GPL-3.0-or-later
"""Repeatable renderer benchmark on the staged mod/ directory (Linux, X11).

Starts the game once per GPU and resolution, toggles the effects over XRCON and
records every frame time with MangoHud. Stores results.csv, summary.md and one
screenshot per stage, so two runs can be compared before and after a change.

    python3 scripts/benchmark_render.py --label baseline
    python3 scripts/benchmark_render.py --label after --compare plans/bench/baseline
"""

import argparse
import csv
import os
import re
import shutil
import socket
import statistics
import subprocess
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MOD = ROOT / "mod"
PORT = 27017  # not the XRCON default, other tools may be using that one

FULL = {
	"r_lighting_brdf": 1, "gl_bump": 1, "gl_specular": 1, "gl_parallax": 2,
	"r_shadows": 4, "gl_dynlight": 1, "gl_posteffects": 1, "r_bloom": 1, "r_tonemap": 1, "gl_hdr": 1,
	"r_cubemap_reflection": 1, "gl_allow_mirrors": 1, "gl_waterblur": 1,
}
STAGES = [
	("full", {}),
	("no_pom", {"gl_parallax": 0}),
	("no_pbr", {"r_lighting_brdf": 0}),
	("no_dynlight", {"gl_dynlight": 0}),
	("no_shadows", {"r_shadows": 0}),
	("no_post", {"gl_posteffects": 0}),
	("no_bloom", {"r_bloom": 0}),
	("no_tonemap", {"r_tonemap": 0}),
	("no_hdr", {"gl_hdr": 0}),
	("no_cubemap", {"r_cubemap_reflection": 0}),
	("no_mirrors", {"gl_allow_mirrors": 0}),
	("no_waterblur", {"gl_waterblur": 0}),
	("minimal", {"r_lighting_brdf": 0, "gl_bump": 0, "gl_specular": 0, "gl_parallax": 0,
		"r_shadows": 0, "gl_dynlight": 0, "gl_posteffects": 0}),
]
SETTLE = 6.0   # shader variants are rebuilt after a cvar change
MEASURE = 6.0


def xrcon(*commands, read=0.3):
	result = subprocess.run([sys.executable, str(ROOT / "scripts/xrcon_cmd.py"), "--port", str(PORT),
		"--read", str(read), *commands], capture_output=True, text=True, timeout=60)
	return result.returncode == 0


def find_window(env):
	"""Largest PrimeXT window as (id, "WxH"); the desktop may clip the requested size."""
	tree = subprocess.run(["xwininfo", "-root", "-tree"], env=env, capture_output=True, text=True).stdout
	found = []
	for line in tree.splitlines():
		size = re.search(r" (\d+)x(\d+)\+", line)
		if size and re.search(r'"PrimeXT"', line):
			w, h = int(size.group(1)), int(size.group(2))
			found.append((w * h, line.split()[0], f"{w}x{h}"))
	return max(found)[1:] if found else (None, "unknown")


def read_frames(folder):
	"""Return (elapsed seconds, frametime ms) pairs from the MangoHud log."""
	logs = [p for p in folder.glob("*.csv") if "summary" not in p.name]
	if not logs:
		return []
	rows = list(csv.reader(logs[0].open()))
	for i, row in enumerate(rows):
		if "frametime" in row and "elapsed" in row:
			f, e = row.index("frametime"), row.index("elapsed")
			return [(float(r[e]) / 1e9, float(r[f])) for r in rows[i + 1:] if len(r) > max(e, f)]
	return []


def run(gpu, width, height, args, out):
	tag = f"{gpu}_{width}x{height}"
	folder = out / tag
	shutil.rmtree(folder, ignore_errors=True)
	folder.mkdir(parents=True)

	env = dict(os.environ)
	env.setdefault("DISPLAY", ":0")
	env.setdefault("XAUTHORITY", f"/run/user/{os.getuid()}/gdm/Xauthority")
	env.update(vblank_mode="0", __GL_SYNC_TO_VBLANK="0", LD_LIBRARY_PATH=".")
	duration = int(args.load + 5 + len(STAGES) * (SETTLE + MEASURE + 4))
	env["MANGOHUD_CONFIG"] = (f"output_folder={folder},autostart_log=1,log_duration={duration},"
		"log_interval=0,no_display")

	backup = {p: p.read_bytes() for p in (MOD / "primext").glob("*.cfg")}
	log = (folder / "game.log").open("w")
	start = time.monotonic()
	game = subprocess.Popen(["mangohud", "--dlsym", "./primext_run", "-gpu", gpu, "-game", "primext",
		"-log", "-dev", "1", "-windowed", "-width", str(width), "-height", str(height),
		"+xrcon_enable", "1", "+xrcon_address", f"127.0.0.1:{PORT}", "+map", args.map],
		cwd=MOD, env=env, stdout=log, stderr=subprocess.STDOUT)
	windows = []
	try:
		time.sleep(args.load)
		xrcon("gl_vsync 0", "fps_max 0")
		window, window_size = find_window(env)
		for name, override in STAGES:
			settings = {**FULL, **override}
			if not xrcon(*(f"{k} {v}" for k, v in settings.items())):
				raise RuntimeError("XRCON command failed, is the game still running?")
			time.sleep(SETTLE)
			begin = time.monotonic() - start
			time.sleep(MEASURE)
			windows.append((name, begin, time.monotonic() - start))
			if window:
				subprocess.run(["import", "-window", window, str(folder / f"{name}.png")], env=env)
		# let MangoHud reach log_duration, it writes the file at that point
		time.sleep(max(0.0, duration + 5 - (time.monotonic() - start)))
	finally:
		xrcon("exit", read=1.0)
		try:
			game.wait(timeout=30)
		except subprocess.TimeoutExpired:
			game.kill()
		for path, data in backup.items():
			path.write_bytes(data)

	text = (folder / "game.log").read_text(errors="replace")
	engine_log = MOD / "engine.log"
	if engine_log.exists():
		text += engine_log.read_text(errors="replace")
		shutil.copy(engine_log, folder / "engine.log")
	match = re.search(r"GL_RENDERER: (.+)", text)
	renderer = match.group(1).strip() if match else "unknown"

	frames = read_frames(folder)
	results = []
	for name, begin, end in windows:
		# MangoHud starts logging about one second after the process
		times = sorted(ft for t, ft in frames if begin - 1.0 <= t <= end - 1.0)
		if not times:
			continue
		results.append({"gpu": gpu, "renderer": renderer, "resolution": f"{width}x{height}", "window": window_size,
			"stage": name, "frames": len(times),
			"fps_avg": round(1000.0 / statistics.fmean(times), 1),
			"ms_avg": round(statistics.fmean(times), 2),
			"ms_p99": round(times[int(len(times) * 0.99)], 2),
			"fps_1pct_low": round(1000.0 / statistics.fmean(times[-max(1, len(times) // 100):]), 1)})
	print(f"{tag}: {renderer}, window {window_size}, {len(frames)} frames logged, exit {game.returncode}", flush=True)
	return results


def main():
	parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
	parser.add_argument("--label", required=True)
	parser.add_argument("--map", default="pbr_test")
	parser.add_argument("--load", type=float, default=25.0, help="seconds until the map is loaded, large maps need more")
	parser.add_argument("--gpu", action="append", choices=["discrete", "integrated"])
	parser.add_argument("--res", action="append", help="WIDTHxHEIGHT")
	parser.add_argument("--compare", type=Path, help="earlier result folder")
	parser.add_argument("--stage", action="append", choices=[name for name, _ in STAGES], help="default: all")
	args = parser.parse_args()
	if args.stage:
		STAGES[:] = [stage for stage in STAGES if stage[0] in args.stage]

	with socket.socket() as probe:
		if probe.connect_ex(("127.0.0.1", PORT)) == 0:
			sys.exit(f"port {PORT} is in use, another game is running")
	out = ROOT / "plans/bench" / args.label
	out.mkdir(parents=True, exist_ok=True)

	results = []
	for gpu in args.gpu or ["discrete", "integrated"]:
		for res in args.res or ["1280x720", "1920x1080"]:
			results += run(gpu, *map(int, res.split("x")), args, out)
	if not results:
		sys.exit("no frame data recorded")

	with (out / "results.csv").open("w", newline="") as handle:
		writer = csv.DictWriter(handle, fieldnames=results[0].keys())
		writer.writeheader()
		writer.writerows(results)

	before = {}
	if args.compare:
		for row in csv.DictReader((args.compare / "results.csv").open()):
			before[row["gpu"], row["resolution"], row["stage"]] = float(row["fps_avg"])
	lines = [f"# Benchmark `{args.label}`, map `{args.map}`", "",
		"| GPU | Resolution | Stage | FPS | ms | p99 ms | 1% low | vs. before |",
		"|---|---|---|---|---|---|---|---|"]
	for r in results:
		old = before.get((r["gpu"], r["resolution"], r["stage"]))
		change = f"{(r['fps_avg'] / old - 1) * 100:+.0f} %" if old else ""
		lines.append(f"| {r['gpu']} | {r['resolution']} | {r['stage']} | {r['fps_avg']} | {r['ms_avg']} "
			f"| {r['ms_p99']} | {r['fps_1pct_low']} | {change} |")
	(out / "summary.md").write_text("\n".join(lines) + "\n")
	print("\n".join(lines))


if __name__ == "__main__":
	main()
