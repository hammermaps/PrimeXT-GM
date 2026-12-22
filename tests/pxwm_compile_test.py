#!/usr/bin/env python3
"""Compile a .map fixture through pxcsg -> pxbsp -format pxwm and validate it.

Requires a user-built PrimeXT devkit (--tools <devkit-dir>) with pxcsg, pxbsp,
pxwmdump and pxwmrun. The default fixture is the existing DSP example map.
"""
import argparse
import hashlib
import pathlib
import re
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


def inject_patch(map_text):
    """Insert a small 4x4 patchDef2 into the first (worldspawn) entity."""
    start = map_text.index("{")
    depth = 0
    end = None
    for pos in range(start, len(map_text)):
        c = map_text[pos]
        if c == "{":
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0:
                end = pos
                break
    if end is None:
        raise SystemExit("could not find worldspawn closing brace")
    rows = []
    for j in range(4):
        cols = []
        for i in range(4):
            x = 300.0 + j * 64.0
            y = 1500.0 + i * 64.0
            z = 64.0 + 24.0 * (j / 3.0) * (i / 3.0)
            cols.append(f"( {x:.1f} {y:.1f} {z:.1f} {i / 3.0:.2f} {j / 3.0:.2f} )")
        rows.append("( " + " ".join(cols) + " )")
    patch = "{\npatchDef2\n{\npatch_tex\n( 4 4 0 0 0 )\n(\n" + "\n".join(rows) + "\n)\n}\n}\n"
    return map_text[:end] + patch + map_text[end:]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--tools", required=True, help="devkit directory with pxcsg/pxbsp/pxwmdump/pxwmrun")
    parser.add_argument("--map", default=str(ROOT / "game_dir/devkit/example_maps/dsp_test.map"))
    parser.add_argument("--keep", action="store_true", help="keep temporary output directory")
    args = parser.parse_args()

    tools = pathlib.Path(args.tools).resolve()
    for tool in ("pxcsg", "pxbsp", "pxvis", "pxrad", "pxwmdump", "pxwmrun"):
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
        log_path = tmp / "demo.log"
        if log_path.is_file():
            log_text = log_path.read_text(errors="replace")
            weld_match = re.search(r"\bwelded_render=(\d+)", log_text)
            if weld_match and int(weld_match.group(1)) == 0:
                raise SystemExit("pxbsp PXWM backend did not weld duplicate render vertices")

        dump = run([tools / "pxwmdump", pxwm], tmp)
        if "PXWM 1.0" not in dump or "cells=" not in dump:
            raise SystemExit("pxwmdump did not report a valid PXWM world")
        neighbor_lines = [line for line in dump.splitlines() if "neighbors=" in line]
        if not neighbor_lines:
            raise SystemExit("pxwmdump did not report cell adjacency")
        if len(neighbor_lines) > 1 and not any(not line.rstrip().endswith("neighbors=0") for line in neighbor_lines):
            raise SystemExit("multi-cell PXWM output has no adjacent-cell links")
        light_match = re.search(r"\blights=(\d+)", dump)
        if not light_match or int(light_match.group(1)) == 0:
            raise SystemExit("light entities were not exported as WLGT chunks")
        asset_match = re.search(r"\bassets=(\d+)", dump)
        if not asset_match or int(asset_match.group(1)) == 0:
            raise SystemExit("material textures were not exported as ASET assets")

        # pxvis in PXWM mode computes and writes the optional global VISI chunk.
        run([tools / "pxvis", "demo.pxwm"], tmp)
        vis_dump = run([tools / "pxwmdump", pxwm], tmp)
        if "visibility_cells=" not in vis_dump or "visibility_cells=0" in vis_dump:
            raise SystemExit("pxvis did not write a VISI chunk")

        # pxrad PXWM metadata pass refreshes WLGT and preserves the other chunks.
        run([tools / "pxrad", "demo.pxwm"], tmp)
        rad_dump = run([tools / "pxwmdump", pxwm], tmp)
        rad_light = re.search(r"\blights=(\d+)", rad_dump)
        if not rad_light or int(rad_light.group(1)) == 0:
            raise SystemExit("pxrad did not preserve/refresh WLGT chunks")
        if "visibility_cells=" not in rad_dump or "patches=" not in rad_dump:
            raise SystemExit("pxrad lost VISI or PATC chunks during PXWM rewrite")
        probe_match = re.search(r"\blight_probes=(\d+)", rad_dump)
        if not probe_match or int(probe_match.group(1)) == 0:
            raise SystemExit("pxrad did not write LPRB SH probes")
        lmap_pages = re.search(r"\blightmap_pages=(\d+)", rad_dump)
        lmap_bindings = re.search(r"\blightmap_bindings=(\d+)", rad_dump)
        if not lmap_pages or int(lmap_pages.group(1)) == 0 or not lmap_bindings or int(lmap_bindings.group(1)) == 0:
            raise SystemExit("pxrad did not write LMAP lightmap pages/bindings")

        # Patch source preservation: a patchDef2 in the .map must reach PXWM as PATC.
        (tmp / "patch.map").write_text(inject_patch(map_path.read_text()))
        run([tools / "pxcsg", "-nowadtextures", "patch"], tmp)
        run([tools / "pxbsp", "-format", "pxwm", "patch"], tmp)
        patch_dump = run([tools / "pxwmdump", tmp / "patch.pxwm"], tmp)
        if "patches=1" not in patch_dump or "grid=4x4" not in patch_dump:
            raise SystemExit("patchDef2 source was not preserved as a PATC chunk")

        # Direct pxcsg backend: writes PXWM without touching a legacy .bsp.
        (tmp / "direct.map").write_text(inject_patch(map_path.read_text()))
        run([tools / "pxcsg", "-format", "pxwm", "-nowadtextures", "direct"], tmp)
        direct_pxwm = tmp / "direct.pxwm"
        if not direct_pxwm.is_file():
            raise SystemExit("pxcsg -format pxwm did not produce direct.pxwm")
        if (tmp / "direct.bsp").exists():
            raise SystemExit("pxcsg -format pxwm created/overwrote direct.bsp")
        direct_dump = run([tools / "pxwmdump", direct_pxwm], tmp)
        if "patch" not in direct_dump or "patches=1" not in direct_dump or "cells=" not in direct_dump:
            raise SystemExit("direct pxcsg PXWM output is missing patches/cells")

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
