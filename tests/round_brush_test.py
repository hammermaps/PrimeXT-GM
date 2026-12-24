#!/usr/bin/env python3
"""Check the round solids pxcsg makes from boxes with "_round".

Requires a devkit (--tools <devkit-dir>) with pxcsg, pxbsp, pxvis, pxrad and
pxwmdump. Reads the vertices of the compiled shapes, no game assets are needed.
"""
import argparse
import math
import pathlib
import struct
import subprocess
import tempfile
from concurrent.futures import ThreadPoolExecutor

LUMP_VERTEXES = 3
LUMP_MODELS = 14


def box(lo, hi, turn=0.0):
    (x0, y0, z0), (x1, y1, z1) = lo, hi
    cx, cy = (x0 + x1) / 2, (y0 + y1) / 2
    c, s = math.cos(math.radians(turn)), math.sin(math.radians(turn))

    def point(p):
        dx, dy = p[0] - cx, p[1] - cy
        return "( %.9f %.9f %.9f )" % (cx + dx * c - dy * s, cy + dx * s + dy * c, p[2])

    faces = [
        (((x0, y0, z1), (x0, y1, z1), (x1, y1, z1)), "[ 1 0 0 0 ] [ 0 -1 0 0 ]"),
        (((x0, y1, z0), (x0, y0, z0), (x1, y0, z0)), "[ 1 0 0 0 ] [ 0 -1 0 0 ]"),
        (((x0, y1, z1), (x0, y0, z1), (x0, y0, z0)), "[ 0 1 0 0 ] [ 0 0 -1 0 ]"),
        (((x1, y1, z0), (x1, y0, z0), (x1, y0, z1)), "[ 0 1 0 0 ] [ 0 0 -1 0 ]"),
        (((x1, y1, z1), (x0, y1, z1), (x0, y1, z0)), "[ 1 0 0 0 ] [ 0 0 -1 0 ]"),
        (((x1, y0, z0), (x0, y0, z0), (x0, y0, z1)), "[ 1 0 0 0 ] [ 0 0 -1 0 ]"),
    ]
    return "{\n" + "".join(f"{' '.join(map(point, pts))} TEST {axes} 0 1 1\n" for pts, axes in faces) + "}\n"


def entity(brushes="", **keys):
    return "{\n" + "".join(f'"{k}" "{v}"\n' for k, v in keys.items()) + brushes + "}\n"


def room():
    r = 256
    walls = [((-r, -r, -r - 16), (r, r, -r)), ((-r, -r, r), (r, r, r + 16)), ((-r - 16, -r, -r), (-r, r, r)),
             ((r, -r, -r), (r + 16, r, r)), ((-r, -r - 16, -r), (r, -r, r)), ((-r, r, -r), (r, r + 16, r))]
    return entity("".join(box(*w) for w in walls), classname="worldspawn")


def run(tools, cwd, tool, *args):
    result = subprocess.run([str(tools / tool), *args], cwd=cwd, text=True, errors="replace",
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    if result.returncode != 0:
        raise SystemExit(result.stdout + f"\n{tool} failed ({result.returncode})")
    return result.stdout


def compile_shape(tools, folder, name, brushes, **keys):
    """Compiles the shape as a brush entity, returns the vertices of the shape and the pxcsg output."""
    source = room() + entity(classname="info_player_start", origin="0 0 200") + entity(brushes, **keys)
    (folder / f"{name}.map").write_text(source)
    log = run(tools, folder, "pxcsg", "-threads", "1", "-format", "bsp30", "-nowadtextures", name)
    run(tools, folder, "pxbsp", "-threads", "1", name)
    data = (folder / f"{name}.bsp").read_bytes()

    def lump(index):
        ofs, size = struct.unpack_from("<ii", data, 4 + index * 8)
        return data[ofs:ofs + size]

    models = lump(LUMP_MODELS)
    vertices = list(struct.iter_unpack("<3f", lump(LUMP_VERTEXES)))
    inside = [v for v in vertices if max(map(abs, v)) < 250]
    return inside, len(models) // 64, log


def close(a, b, tolerance=0.05):
    return abs(a - b) <= tolerance


def check(condition, message):
    if not condition:
        raise SystemExit(f"FAILED: {message}")


def bounds(points):
    return [min(p[a] for p in points) for a in range(3)] + [max(p[a] for p in points) for a in range(3)]


def check_bounds(points, expected, name):
    got = bounds(points)
    check(all(close(a, b) for a, b in zip(got, expected)), f"{name}: bounds {got}, expected {expected}")


def check_shapes(tools, folder):
    lo, hi = (-48, -48, -64), (48, 48, 64)
    full = [*lo, *hi]

    def cylinder():
        points, models, _ = compile_shape(tools, folder, "cylinder", box(lo, hi), classname="func_wall", _round="cylinder")
        check(models == 2, "cylinder: brush entity was lost")
        check_bounds(points, full, "cylinder")
        check(all(close(math.hypot(p[0], p[1]), 48) for p in points), "cylinder: vertex not on the circle")
        check(len({(round(p[0], 1), round(p[1], 1)) for p in points}) == 24, "cylinder: expected 24 automatic segments")

    def detail():
        points, models, _ = compile_shape(tools, folder, "detail", box(lo, hi), classname="func_detail_round", _round_segments="8")
        check(models == 1, "func_detail_round was not merged into the world")
        check_bounds(points, full, "func_detail_round")
        check(len({(round(p[0], 1), round(p[1], 1)) for p in points}) == 8, "func_detail_round: expected 8 segments")

    def turned():
        points, _, _ = compile_shape(tools, folder, "turned", box(lo, hi, 30), classname="func_wall", _round="cylinder")
        check(all(close(math.hypot(p[0], p[1]), 48) for p in points), "turned box: vertex not on the circle")

    def cone():
        points, _, _ = compile_shape(tools, folder, "cone", box(lo, hi), classname="func_wall", _round="cylinder", _round_taper="0")
        check_bounds(points, full, "cone")
        check(all(close(math.hypot(p[0], p[1]), 48 * (64 - p[2]) / 128) for p in points), "cone: vertex not on the slope")

    def lying_pipe():
        points, _, _ = compile_shape(tools, folder, "pipe", box((-64, -48, -48), (64, 48, 48)), classname="func_wall",
                                     _round="pipe", _round_axis="x", _round_wall="8")
        radii = {round(math.hypot(p[1], p[2])) for p in points}
        check(radii == {40, 48}, f"pipe: radii {radii}")
        check_bounds(points, [-64, -48, -48, 64, 48, 48], "pipe")

    def arch():
        points, _, _ = compile_shape(tools, folder, "arch", box((-60, -20, -60), (60, 20, 0)), classname="func_wall",
                                     _round="arch", _round_wall="10")
        radii = {round(math.hypot(p[0], p[2] + 60)) for p in points}
        check(radii == {50, 60}, f"arch: radii {radii}")

    def gate():
        points, _, _ = compile_shape(tools, folder, "gate", box((-60, -10, -100), (60, 10, 60)), classname="func_wall",
                                     _round="gate", _round_wall="10")
        check_bounds(points, [-60, -10, -100, 60, 10, 60], "gate")
        # straight up to z = 0, above it a half circle with a radius of 50
        opening = [p for p in points if abs(p[0]) < 50.05 and p[2] < 59.9]
        check(all(close(abs(p[0]), 50) if p[2] < 0.05 else close(math.hypot(p[0], p[2]), 50) for p in opening),
              "gate: vertex not on the opening")
        check(any(close(p[2], 50) for p in opening), "gate: opening has no top")

    def ball():
        points, _, log = compile_shape(tools, folder, "ball", box((-48, -48, -48), (48, 48, 48)), classname="func_wall", _round="ball")
        check(all(close(math.sqrt(sum(c * c for c in p)), 48, 0.1) for p in points), "ball: vertex not on the surface")
        check("Illegal" not in log and "invalid sides" not in log, "ball: broken sides")

    def dome():
        points, _, _ = compile_shape(tools, folder, "dome", box((-48, -48, 0), (48, 48, 48)), classname="func_wall", _round="dome")
        check_bounds(points, [-48, -48, 0, 48, 48, 48], "dome")
        check(all(close(math.sqrt(sum(c * c for c in p)), 48, 0.1) for p in points), "dome: vertex not on the surface")

    def rejected():
        for name, message, keys in (("shape", "unknown _round shape", {"_round": "star"}),
                                    ("wall", "does not fit into the box", {"_round": "pipe", "_round_wall": "48"})):
            points, _, log = compile_shape(tools, folder, name, box(lo, hi), classname="func_wall", **keys)
            check(message in log, f"{name}: no warning")
            check(len({tuple(map(round, p)) for p in points}) == 8, f"{name}: the box was changed")
        wedge = box(lo, hi).splitlines()
        wedge = "\n".join(wedge[:-1] + ["( 48 0 64 ) ( 0 48 64 ) ( 0 48 -64 ) TEST [ 1 0 0 0 ] [ 0 0 -1 0 ] 0 1 1", "}"]) + "\n"
        _, _, log = compile_shape(tools, folder, "wedge", wedge, classname="func_wall", _round="cylinder")
        check("only boxes can be rounded" in log, "wedge: no warning")

    def smooth_normals():
        source = room() + entity(box(lo, hi), classname="func_detail_round") + \
            entity(classname="info_player_start", origin="0 0 200") + entity(classname="light", origin="150 0 0", _light="255 255 255 300")
        (folder / "smooth.map").write_text(source)
        run(tools, folder, "pxcsg", "-format", "pxwm", "-nowadtextures", "smooth")
        smooth = {}
        for tool in ("pxbsp", "pxvis", "pxrad"):
            smooth[tool] = int(run(tools, folder, tool, "smooth").rsplit("smooth_vertices=", 1)[1].split()[0])
        check("PXWM 1.0" in run(tools, folder, "pxwmdump", "smooth.pxwm"), "smooth: no valid PXWM map")
        # four corners of every facet are blended, the ends and the room stay flat
        check(smooth["pxbsp"] == 0 and smooth["pxrad"] >= 24 * 4, f"smooth: blended vertices {smooth}")
        check(smooth["pxrad"] <= 24 * 8, f"smooth: flat faces were blended {smooth}")

    def solid_curve():
        rows = []
        for i in range(9):
            r = 48 / math.cos(math.pi / 4) if i % 2 else 48
            x, y = r * math.cos(i * math.pi / 4), r * math.sin(i * math.pi / 4)
            rows.append("( " + " ".join(f"( {x:.6f} {y:.6f} {z} {i / 2} {z / 128} )" for z in (-64, 0, 64)) + " )")
        curve = "{\npatchDef2\n{\nTEST\n( 9 3 0 0 0 )\n(\n" + "\n".join(rows) + "\n)\n}\n}\n"
        solid = {}
        for name, form, keys in (("solid", "pxwm", {}), ("passable", "pxwm", {"zhlt_noclip": "1"}), ("bsp30", "bsp30", {})):
            (folder / f"curve_{name}.map").write_text(
                room() + entity(classname="info_player_start", origin="0 0 200") + entity(curve, classname="func_wall", **keys))
            run(tools, folder, "pxcsg", "-threads", "1", "-format", form, "-nowadtextures", f"curve_{name}")
            run(tools, folder, "pxbsp", "-threads", "1", f"curve_{name}")
            data = (folder / f"curve_{name}.{'pxb' if form == 'pxwm' else 'bsp'}").read_bytes()
            ofs, size = struct.unpack_from("<ii", data, 4 + LUMP_MODELS * 8)
            check(size // 64 == 2, f"curve {name}: brush entity was lost")
            # first clipnode of the standing player, negative numbers are the contents of an empty hull
            solid[name] = struct.unpack_from("<i", data, ofs + 64 + 36 + 4)[0] >= 0
        check(solid == {"solid": True, "passable": False, "bsp30": False}, f"curve: solid {solid}")

    tests = [solid_curve, cylinder, detail, turned, cone, lying_pipe, arch, gate, ball, dome, rejected, smooth_normals]
    with ThreadPoolExecutor(4) as pool:
        for test, future in [(t, pool.submit(t)) for t in tests]:
            future.result()
            print(f"ok {test.__name__}")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--tools", required=True, help="devkit directory")
    args = parser.parse_args()
    tools = pathlib.Path(args.tools).resolve()
    with tempfile.TemporaryDirectory(prefix="round_brush_") as tmp:
        check_shapes(tools, pathlib.Path(tmp))
    print("round brush test passed")


if __name__ == "__main__":
    main()
