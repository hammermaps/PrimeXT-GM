#!/usr/bin/env python3
"""Compile a .map fixture through pxcsg -> pxbsp -format pxwm and validate it.

Requires a user-built PrimeXT devkit (--tools <devkit-dir>) with pxcsg, pxbsp,
pxwmdump and pxwmrun. The default fixture is the existing DSP example map.
"""
import argparse
import hashlib
import pathlib
import shutil
import subprocess
import sys
import tempfile


ROOT = pathlib.Path(__file__).resolve().parents[1]


def run(cmd, cwd):
    result = subprocess.run(cmd, cwd=cwd, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    if result.returncode != 0:
        sys.stderr.write(result.stdout)
        raise SystemExit(f"command failed ({result.returncode}): {' '.join(map(str, cmd))}")
    return result.stdout


def sha256(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--tools", required=True, help="devkit directory with pxcsg/pxbsp/pxwmdump/pxwmrun")
    parser.add_argument("--map", default=str(ROOT / "game_dir/devkit/example_maps/dsp_test.map"))
    parser.add_argument("--keep", action="store_true", help="keep temporary output directory")
    args = parser.parse_args()

    tools = pathlib.Path(args.tools).resolve()
    for tool in ("pxcsg", "pxbsp", "pxwmdump", "pxwmrun"):
        if not (tools / tool).is_file():
            raise SystemExit(f"missing devkit tool: {tools / tool}")
    map_path = pathlib.Path(args.map).resolve()
    if not map_path.is_file():
        raise SystemExit(f"missing map fixture: {map_path}")

    tmp = pathlib.Path(tempfile.mkdtemp(prefix="pxwm_compile_"))
    try:
        shutil.copyfile(map_path, tmp / "demo.map")
        run([tools / "pxcsg", "-nowadtextures", "demo"], tmp)
        bsp = tmp / "demo.bsp"
        if not bsp.is_file():
            raise SystemExit("pxcsg did not produce demo.bsp")
        bsp_before = sha256(bsp)

        run([tools / "pxbsp", "-format", "pxwm", "demo"], tmp)
        pxwm = tmp / "demo.pxwm"
        if not pxwm.is_file():
            raise SystemExit("pxbsp -format pxwm did not produce demo.pxwm")
        if sha256(bsp) != bsp_before:
            raise SystemExit("pxbsp -format pxwm modified the intermediate demo.bsp")

        dump = run([tools / "pxwmdump", pxwm], tmp)
        if "PXWM 1.0" not in dump or "cells=" not in dump:
            raise SystemExit("pxwmdump did not report a valid PXWM world")
        neighbor_lines = [line for line in dump.splitlines() if "neighbors=" in line]
        if not neighbor_lines:
            raise SystemExit("pxwmdump did not report cell adjacency")
        if len(neighbor_lines) > 1 and not any(not line.rstrip().endswith("neighbors=0") for line in neighbor_lines):
            raise SystemExit("multi-cell PXWM output has no adjacent-cell links")

        # The legacy default must still produce/refresh BSP30 when -format is omitted.
        shutil.copyfile(map_path, tmp / "legacy.map")
        run([tools / "pxcsg", "-nowadtextures", "legacy"], tmp)
        legacy_bsp = tmp / "legacy.bsp"
        if not legacy_bsp.is_file():
            raise SystemExit("legacy pxcsg run did not produce legacy.bsp")
        run([tools / "pxbsp", "legacy"], tmp)
        if not legacy_bsp.is_file() or (tmp / "legacy.pxwm").exists():
            raise SystemExit("default pxbsp run did not stay on the BSP30 path")

        print("PXWM compile integration passed")
        print(f"map: {map_path}")
        print(dump.splitlines()[-3] if len(dump.splitlines()) >= 3 else "ok")
        if args.keep:
            print(f"kept output: {tmp}")
    finally:
        if not args.keep and tmp.exists():
            shutil.rmtree(tmp)


if __name__ == "__main__":
    main()
