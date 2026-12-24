#!/usr/bin/env python3
# Copyright (C) 2026 PrimeXT contributors
# SPDX-License-Identifier: GPL-3.0-or-later
"""Generates the example plants in models/foliage: trees, bushes, grass and flowers.

Everything is computed, no foreign assets are needed. The models show how plants
for env_foliage are built: the body part "studioLOD" holds the levels of detail,
the normals of the leaves point away from the middle of the crown.

  python3 scripts/asset_tools/make_foliage_models.py --tools build/Debug/primext/devkit
"""
import argparse, math, random, shutil, subprocess, sys, tempfile
from pathlib import Path
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[2]
MASK = (0, 0, 255)


def leaves(path, seed, hue, blossom=None):
    """A twig full of leaves, blue is transparent."""
    rnd = random.Random(seed)
    size, big = 256, 1024
    img = Image.new("RGB", (big, big), MASK)
    draw = ImageDraw.Draw(img)
    for n in range(520):
        shade = 0.45 + 0.55 * n / 520 + rnd.uniform(-0.12, 0.12)    # the last ones are on top
        angle, dist = rnd.uniform(0, math.tau), math.sqrt(rnd.random()) * 0.42 * big
        x, y = big / 2 + math.cos(angle) * dist, big / 2 + math.sin(angle) * dist
        turn, length, width = rnd.uniform(0, math.tau), rnd.uniform(38, 62), rnd.uniform(13, 21)
        points = []
        for i in range(12):
            t = i / 12 * math.tau
            px, py = math.cos(t) * length, math.sin(t) * width * (1 - 0.35 * math.cos(t))
            points.append((x + px * math.cos(turn) - py * math.sin(turn), y + px * math.sin(turn) + py * math.cos(turn)))
        color = tuple(max(0, min(250, int(c * shade))) for c in hue)
        draw.polygon(points, fill=color)
        draw.line([points[0], points[6]], fill=tuple(int(c * 0.75) for c in color), width=3)
    for n in range(26 if blossom else 0):
        angle, dist = rnd.uniform(0, math.tau), math.sqrt(rnd.random()) * 0.4 * big
        petals(draw, big / 2 + math.cos(angle) * dist, big / 2 + math.sin(angle) * dist, 40, blossom, (236, 200, 70), 5, rnd)
    save_masked(img, size, path)


def petals(draw, x, y, radius, color, middle, count, rnd, flat=1.0):
    turn = rnd.uniform(0, math.tau)
    for i in range(count):
        a = turn + i / count * math.tau
        px, py, r = x + math.cos(a) * radius * 0.55, y + math.sin(a) * radius * 0.55 * flat, radius * 0.5
        shade = rnd.uniform(0.8, 1.0)
        draw.ellipse((px - r, py - r * flat, px + r, py + r * flat), fill=tuple(int(c * shade) for c in color))
    r = radius * 0.3
    draw.ellipse((x - r, y - r * flat, x + r, y + r * flat), fill=middle)


def needles(path, seed, hue):
    """Branch of a conifer, the stem is on the left."""
    rnd = random.Random(seed)
    big = 1024
    img = Image.new("RGB", (big, big), MASK)
    draw = ImageDraw.Draw(img)
    for x in range(10, 990, 5):
        reach = (1 - x / big) * 400 + 45
        for side in (-1, 1):
            shade = rnd.uniform(0.55, 1.0)
            draw.line([(x, big / 2), (min(big - 4, x + reach * 0.55), big / 2 + side * reach * rnd.uniform(0.75, 1.0))],
                      fill=tuple(int(c * shade) for c in hue), width=11)
    draw.line([(0, big / 2), (980, big / 2)], fill=(86, 64, 44), width=16)
    save_masked(img, 256, path)


def frond(path, seed, hue):
    """Leaf of a fern, the root is at the bottom."""
    rnd = random.Random(seed)
    big = 1024
    img = Image.new("RGB", (big, big), MASK)
    draw = ImageDraw.Draw(img)
    for i in range(30):
        y = 960 - i * 31
        reach = 440 * math.sin((i + 4) / 34 * math.pi) ** 0.8
        for side in (-1, 1):
            shade = rnd.uniform(0.7, 1.0)
            tip = (big / 2 + side * reach, y - reach * 0.35)
            draw.polygon([(big / 2, y - 17), (big / 2 + side * reach * 0.5, y - reach * 0.17 - 20), tip, (big / 2, y + 17)],
                         fill=tuple(int(c * shade) for c in hue))
    draw.line([(big / 2, 1020), (big / 2, 30)], fill=tuple(int(c * 0.6) for c in hue), width=12)
    save_masked(img, 128, path)


def blades(path, seed, hue, count=46, ears=None):
    """Tuft of grass, with ears it is reed."""
    rnd = random.Random(seed)
    big = 1024
    img = Image.new("RGB", (big, big), MASK)
    draw = ImageDraw.Draw(img)
    for n in range(count):
        x0 = big / 2 + rnd.gauss(0, 120)
        height, lean = rnd.uniform(0.45, 0.95) * big, rnd.gauss(0, 190)
        width, shade = rnd.uniform(13, 22), rnd.uniform(0.55, 1.0)
        left, right = [], []
        for i in range(9):
            t = i / 8
            x, y, w = x0 + lean * t * t, big - height * t, width * (1 - t * 0.9)
            left.append((x - w, y))
            right.append((x + w, y))
        draw.polygon(left + right[::-1], fill=tuple(int(c * shade) for c in hue))
        if ears and n % 4 == 0:
            x, y = left[-1]
            draw.ellipse((x - 20, y - 20, x + 24, y + 130), fill=ears)
    save_masked(img, 128, path)


def flowers(path, seed, color, middle, count):
    rnd = random.Random(seed)
    big = 1024
    img = Image.new("RGB", (big, big), MASK)
    draw = ImageDraw.Draw(img)
    heads = []
    for n in range(9):
        x0, x1, y1 = big / 2 + rnd.gauss(0, 90), big * (n + 0.5) / 9, rnd.uniform(140, 520)
        draw.line([(x0, big), ((x0 + x1) / 2 + rnd.uniform(-40, 40), (big + y1) / 2), (x1, y1)], fill=(74, 118, 44), width=15)
        for side in (-1, 1):
            y = rnd.uniform(620, 900)
            draw.polygon([(x0, y + 60), (x0 + side * 50, y - 40), (x0 + side * 120, y - 90), (x0 + side * 70, y + 10)], fill=(88, 134, 50))
        heads.append((min(max(x1, 100), big - 100), y1))
    for x, y in heads:
        petals(draw, x, y, 84, color, middle, count, rnd, 0.8)
    save_masked(img, 128, path)


def save_masked(img, size, path):
    """8 bit with the transparent color as the last one of the palette."""
    mask = Image.new("L", img.size)
    mask.putdata([0 if p == MASK else 255 for p in img.getdata()])
    mask = mask.resize((size, size), Image.BOX).point(lambda v: 255 if v > 110 else 0)
    # transparent texels get the average color, it shows at the borders of the leaves
    small = img.resize((size, size), Image.NEAREST)
    pixels = [p if p != MASK else None for p in small.getdata()]
    known = [p for p in pixels if p]
    average = tuple(sum(p[c] for p in known) // len(known) for c in range(3))
    small.putdata([p or average for p in pixels])
    out = small.quantize(255)
    data = [255 if not m else c for c, m in zip(out.getdata(), mask.getdata())]
    palette = (out.getpalette() + [0] * 768)[:765] + list(MASK)
    out = Image.new("P", (size, size))
    out.putdata(data)
    out.putpalette(palette)
    out.save(path)


def bark(path, seed, hue=(118, 92, 68), spots=0):
    rnd = random.Random(seed)
    img = Image.new("RGB", (64, 128))
    columns = [rnd.uniform(-1, 1) for _ in range(64)]
    for y in range(128):
        for x in range(64):
            ridge = columns[int(x + 2.5 * math.sin(y / 128 * math.tau * 2)) % 64]
            v = 0.62 + ridge * 0.22 + rnd.uniform(-0.09, 0.09)
            img.putpixel((x, y), tuple(int(c * v) for c in hue))
    draw = ImageDraw.Draw(img)
    for n in range(spots):
        x, y, w = rnd.randrange(64), rnd.randrange(128), rnd.randrange(5, 20)
        draw.ellipse((x - w, y - 1, x + w, y + rnd.randrange(1, 4)), fill=(38, 34, 32))
    img.quantize(256).save(path)


def unit(v):
    length = math.sqrt(sum(c * c for c in v)) or 1.0
    return tuple(c / length for c in v)


class Mesh:
    def __init__(self):
        self.triangles = []

    def quad(self, texture, corners, normals, uvs):
        for i in ((0, 1, 2), (0, 2, 3)):
            self.triangles.append((texture, [(corners[k], normals[k], uvs[k]) for k in i]))

    def stem(self, start, end, r0, r1, sides, height):
        axis = unit(tuple(b - a for a, b in zip(start, end)))
        side = unit((axis[1], -axis[0], 0.0)) if abs(axis[2]) < 0.99 else (1.0, 0.0, 0.0)
        other = (axis[1] * side[2] - axis[2] * side[1], axis[2] * side[0] - axis[0] * side[2], axis[0] * side[1] - axis[1] * side[0])
        ring = []
        for i in range(sides + 1):
            a = i / sides * math.tau
            ring.append(tuple(side[c] * math.cos(a) + other[c] * math.sin(a) for c in range(3)))
        for i in range(sides):
            n0, n1 = ring[i], ring[i + 1]
            low = [tuple(start[c] + n[c] * r0 for c in range(3)) for n in (n0, n1)]
            top = [tuple(end[c] + n[c] * r1 for c in range(3)) for n in (n0, n1)]
            u0, u1 = i / sides, (i + 1) / sides
            self.quad("bark.bmp", [low[0], low[1], top[1], top[0]], [n0, n1, n1, n0],
                      [(u0, 0.0), (u1, 0.0), (u1, height), (u0, height)])

    def card(self, center, middle, size, rnd):
        yaw, tilt = rnd.uniform(0, math.tau), rnd.uniform(-0.6, 0.6)
        right = (math.cos(yaw), math.sin(yaw), 0.0)
        up = (-math.sin(yaw) * math.sin(tilt), math.cos(yaw) * math.sin(tilt), math.cos(tilt))
        corners, uvs = [], [(0.0, 0.0), (1.0, 0.0), (1.0, 1.0), (0.0, 1.0)]
        for u, v in uvs:
            corners.append(tuple(center[c] + (right[c] * (u - 0.5) + up[c] * (v - 0.5)) * size for c in range(3)))
        normals = [unit(tuple(p[c] - middle[c] + (0.0, 0.0, size * 0.3)[c] for c in range(3))) for p in corners]
        self.quad("leaves.bmp", corners, normals, uvs)

    def save(self, path):
        with open(path, "w") as out:
            out.write('version 1\nnodes\n0 "root" -1\nend\nskeleton\ntime 0\n0 0 0 0 0 0 0\nend\ntriangles\n')
            for texture, verts in self.triangles:
                out.write(texture + "\n")
                for p, n, t in verts:
                    out.write("0 " + " ".join(f"{v:.4f}" for v in (*p, *n, *t)) + "\n")
            out.write("end\n")


def crown(mesh, middle, radius, height, count, size, seed):
    rnd = random.Random(seed)
    for i in range(count):
        # even spread over a ball, most of it near the surface
        z = 1 - 2 * (i + 0.5) / count
        a = i * 2.399963 + rnd.uniform(-0.3, 0.3)
        r = rnd.uniform(0.55, 0.85)
        ring = math.sqrt(1 - z * z)
        center = (middle[0] + math.cos(a) * ring * r * radius, middle[1] + math.sin(a) * ring * r * radius, middle[2] + z * r * height)
        mesh.card(center, middle, size * rnd.uniform(0.85, 1.15), rnd)


def cross(mesh, width, height, quads, texture="leaves.bmp"):
    """Upright quads through the middle, lit like the ground."""
    up = (0.0, 0.0, 1.0)
    for i in range(quads):
        a = i / quads * math.pi
        x, y = math.cos(a) * width / 2, math.sin(a) * width / 2
        mesh.quad(texture, [(-x, -y, -1), (x, y, -1), (x, y, height), (-x, -y, height)], [up] * 4, [(0.0, 0.0), (1.0, 0.0), (1.0, 1.0), (0.0, 1.0)])


def tree(lod, seed=11, middle=205.0, radius=105, height=95, trunk=10, branches=True):
    mesh = Mesh()
    sides, cards, size = ((8, 90, 0.74), (5, 36, 1.06), (3, 14, 1.57))[lod]
    top = middle + height * 0.45
    mesh.stem((0, 0, -12), (3, 2, top * 0.48), trunk, trunk * 0.7, sides, 2.0)
    mesh.stem((3, 2, top * 0.48), (0, 0, top), trunk * 0.7, 2, sides, 2.0)
    if lod < 2 and branches:
        rnd = random.Random(5)
        for i in range(7 if lod == 0 else 4):
            a, z = i * 2.4, middle - height * 0.9 + i * 14
            end = (math.cos(a) * radius * 0.6, math.sin(a) * radius * 0.6, z + rnd.uniform(35, 55))
            mesh.stem((2, 1, z), end, trunk * 0.32, 1.0, 4 if lod == 0 else 3, 1.0)
    crown(mesh, (0.0, 0.0, middle), radius, height, cards, size * radius, seed)
    return mesh


def birch(lod):
    return tree(lod, 17, 215.0, 72, 120, 6)


def autumn(lod):
    return tree(lod, 29, 190.0, 95, 85, 9)


def conifer(lod):
    mesh = Mesh()
    rnd = random.Random(31)
    sides, layers, count = ((7, 14, 8), (5, 10, 7), (3, 8, 5))[lod]
    mesh.stem((0, 0, -12), (0, 0, 300), 9, 1, sides, 3.0)
    for layer in range(layers):
        t = layer / (layers - 1)
        z, reach = 45 + t * 245, 100 * (1 - t) + 16
        for i in range(count):
            a = i / count * math.tau + layer * 1.1 + rnd.uniform(-0.15, 0.15)
            out, side = (math.cos(a), math.sin(a), 0.0), (-math.sin(a), math.cos(a), 0.0)
            half, drop = reach * (0.5 + 0.12 * lod), reach * 0.5
            normal = unit((out[0] * 0.7, out[1] * 0.7, 0.8))
            for bend in (-0.25, 0.25) if lod == 0 else (0.0,):
                corners = [tuple(out[c] * r + side[c] * w * half + (0, 0, z - drop * r / reach + w * bend * half)[c] for c in range(3))
                           for r, w in ((0, -1), (reach, -1), (reach, 1), (0, 1))]
                mesh.quad("leaves.bmp", corners, [normal] * 4, [(0.0, 0.0), (1.0, 0.0), (1.0, 1.0), (0.0, 1.0)])
    return mesh


def deadtree(lod):
    mesh = Mesh()
    rnd = random.Random(41)

    def grow(start, direction, length, radius, depth):
        end = tuple(start[c] + direction[c] * length for c in range(3))
        mesh.stem(start, end, radius, radius * 0.6, max(3, (7, 5, 3)[lod] - depth), length / 60)
        if depth < (3, 2, 1)[lod]:
            for i in range(3):
                spread = tuple(direction[c] + rnd.uniform(-0.8, 0.8) for c in range(3))
                grow(end, unit((spread[0], spread[1], abs(spread[2]) * 0.8)), length * rnd.uniform(0.55, 0.75), radius * 0.55, depth + 1)
    grow((0, 0, -12), unit((0.05, 0.02, 1)), 105, 9, 0)
    return mesh


def bush(lod, seed=23, radius=38, height=26):
    mesh = Mesh()
    cards, size = ((34, 1.1), (12, 1.63))[lod]
    crown(mesh, (0.0, 0.0, height), radius, height, cards, size * radius, seed)
    return mesh


def blossom_bush(lod):
    return bush(lod, 37, 32, 36)


def fern(lod):
    mesh = Mesh()
    count = (9, 5)[lod]
    for i in range(count):
        a = i / count * math.tau
        out, side = (math.cos(a), math.sin(a)), (-math.sin(a), math.cos(a))
        points, last = [(0, -1), (17, 21), (36, 17)], None
        if lod == 1:
            points = [(0, -1), (34, 23)]
        for n, (r, z) in enumerate(points):
            w = 12 if lod == 0 else 17
            row = [(out[0] * r + side[0] * k * w, out[1] * r + side[1] * k * w, z) for k in (-1, 1)]
            if last:
                v0, v1 = (n - 1) / (len(points) - 1), n / (len(points) - 1)
                normal = unit((out[0] * 0.3, out[1] * 0.3, 1.0))
                mesh.quad("leaves.bmp", [last[0], last[1], row[1], row[0]], [normal] * 4, [(0.0, v0), (1.0, v0), (1.0, v1), (0.0, v1)])
            last = row
    return mesh


def tuft(width, height):
    def build(lod):
        mesh = Mesh()
        cross(mesh, width, height, (3, 2)[lod])
        return mesh
    return build


def plants():
    """name, mesh, levels, texture of the leaves, texture of the bark or None"""
    white, yellow = (238, 236, 226), (232, 196, 52)
    yield "tree", tree, 3, lambda p: leaves(p, 3, (96, 138, 52)), lambda p: bark(p, 5)
    yield "birch", birch, 3, lambda p: leaves(p, 6, (134, 160, 62)), lambda p: bark(p, 7, (226, 224, 214), 26)
    yield "autumn", autumn, 3, lambda p: leaves(p, 8, (206, 112, 34)), lambda p: bark(p, 9, (104, 84, 66))
    yield "conifer", conifer, 3, lambda p: needles(p, 10, (58, 98, 58)), lambda p: bark(p, 11, (112, 78, 56))
    yield "deadtree", deadtree, 3, None, lambda p: bark(p, 12, (142, 132, 120))
    yield "bush", bush, 2, lambda p: leaves(p, 4, (112, 146, 62)), None
    yield "bush_blossom", blossom_bush, 2, lambda p: leaves(p, 13, (84, 126, 56), (226, 126, 168)), None
    yield "fern", fern, 2, lambda p: frond(p, 14, (92, 148, 58)), None
    yield "grass_tall", tuft(34, 34), 2, lambda p: blades(p, 15, (120, 158, 64)), None
    yield "grass_dry", tuft(30, 28), 2, lambda p: blades(p, 16, (188, 168, 98), 34), None
    yield "reed", tuft(38, 72), 2, lambda p: blades(p, 17, (128, 146, 74), 30, (110, 72, 40)), None
    for n, (name, color, middle, count) in enumerate((("red", (204, 38, 30), (40, 30, 30), 4), ("yellow", yellow, (190, 130, 30), 6),
                                                      ("blue", (84, 104, 216), (230, 226, 200), 5), ("white", white, yellow, 8),
                                                      ("violet", (150, 74, 186), yellow, 5))):
        yield f"flower_{name}", tuft(16, 15), 2, lambda p, a=(20 + n, color, middle, count): flowers(p, *a), None


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--tools", type=Path, required=True, help="folder with pxstudiomdl")
    parser.add_argument("--output", type=Path, default=ROOT / "game_dir/models/foliage")
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    tool = args.tools.resolve() / ("pxstudiomdl.exe" if sys.platform == "win32" else "pxstudiomdl")

    for name, build, lods, leaf_texture, bark_texture in plants():
        with tempfile.TemporaryDirectory() as tmp:
            tmp = Path(tmp)
            if leaf_texture:
                leaf_texture(tmp / "leaves.bmp")
            if bark_texture:
                bark_texture(tmp / "bark.bmp")
            masked = '$texrendermode "leaves.bmp" "masked"' if leaf_texture else ""
            counts = []
            for lod in range(lods):
                mesh = build(lod)
                mesh.save(tmp / f"lod{lod}.smd")
                counts.append(len(mesh.triangles))
            studios = "\n".join(f'studio "lod{lod}"' for lod in range(lods))
            (tmp / f"{name}.qc").write_text(f'''$modelname "{name}.mdl"
$cd "."
$cdtexture "."
$scale 1.0
{masked}
$bodygroup "studioLOD"
{{
{studios}
}}
$sequence "idle" "lod0" fps 1
''')
            run = subprocess.run([str(tool), f"{name}.qc"], cwd=tmp, capture_output=True, text=True)
            if not (tmp / f"{name}.mdl").exists():
                sys.exit(run.stdout + run.stderr)
            shutil.copy(tmp / f"{name}.mdl", args.output / f"{name}.mdl")
            print(f"{name}.mdl: {' / '.join(map(str, counts))} triangles")


if __name__ == "__main__":
    main()
