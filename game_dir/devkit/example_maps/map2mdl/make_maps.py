#!/usr/bin/env python3
# Copyright (C) 2026 PrimeXT contributors
# SPDX-License-Identifier: GPL-3.0-or-later
"""Writes shed.map (a small building for pxmap2mdl) and map2mdl_test.map, which shows the
building made of brushes next to the model.   python3 make_maps.py"""
from pathlib import Path

HERE = Path(__file__).resolve().parent
WAD = '"mapversion" "220"\n"wad" "coldstart.wad"\n'


def side(a, b, c, texture, normal, scale):
    axis = max(range(3), key=lambda i: abs(normal[i]))
    s, t = (((0, 1, 0), (0, 0, -1)), ((1, 0, 0), (0, 0, -1)), ((1, 0, 0), (0, -1, 0)))[axis]
    points = " ".join("( %g %g %g )" % p for p in (a, b, c))
    return "%s %s [ %g %g %g 0 ] [ %g %g %g 0 ] 0 %g %g" % (points, texture, *s, *t, scale, scale)


def box(x0, y0, z0, x1, y1, z1, texture, scale=0.5, **sides):
    """sides: other textures for top, bottom, east, west, north, south"""
    faces = (("top", (0, 0, 1), (x0, y0, z1), (x0, y1, z1), (x1, y1, z1)), ("bottom", (0, 0, -1), (x0, y1, z0), (x0, y0, z0), (x1, y0, z0)),
             ("east", (1, 0, 0), (x1, y1, z0), (x1, y0, z0), (x1, y0, z1)), ("west", (-1, 0, 0), (x0, y0, z0), (x0, y1, z0), (x0, y1, z1)),
             ("north", (0, 1, 0), (x0, y1, z0), (x1, y1, z0), (x1, y1, z1)), ("south", (0, -1, 0), (x1, y0, z0), (x0, y0, z0), (x0, y0, z1)))
    return "{\n" + "\n".join(side(a, b, c, sides.get(name, texture), n, scale) for name, n, a, b, c in faces) + "\n}\n"


def ramp(x0, x1, y0, y1, z, high, texture):
    """rises to the east"""
    slope = (-high, 0, x1 - x0)
    return "{\n" + "\n".join((
        side((x0, y0, z), (x0, y1, z), (x1, y1, z + high), texture, slope, 1), side((x0, y1, z - 1), (x0, y0, z - 1), (x1, y0, z - 1), texture, (0, 0, -1), 1),
        side((x1, y1, z), (x1, y0, z), (x1, y0, z + 1), texture, (1, 0, 0), 1), side((x0, y0, z), (x0, y1, z), (x0, y1, z + 1), texture, (-1, 0, 0), 1),
        side((x0, y1, z), (x1, y1, z), (x1, y1, z + 1), texture, (0, 1, 0), 1), side((x1, y0, z), (x0, y0, z), (x0, y0, z + 1), texture, (0, -1, 0), 1))) + "\n}\n"


def entity(name, brushes="", **keys):
    return "{\n" + '"classname" "%s"\n' % name + "".join('"%s" "%s"\n' % k for k in keys.items()) + brushes + "}\n"


def shed():
    """A room of 256 x 192 with a door to the south, stairs outside lead to the roof."""
    walls = box(0, 0, 0, 256, 192, 8, "CS_PLANKS")                                    # floor
    walls += box(0, 176, 8, 256, 192, 128, "CS_CONCWALL") + box(0, 0, 8, 16, 176, 128, "CS_CONCWALL") + box(240, 0, 8, 256, 176, 128, "CS_CONCWALL")
    walls += box(16, 0, 8, 96, 16, 128, "CS_CONCWALL") + box(160, 0, 8, 240, 16, 128, "CS_CONCWALL") + box(96, 0, 104, 160, 16, 128, "CS_CONCWALL")
    walls += box(-8, -8, 128, 264, 200, 136, "CS_CONC", bottom="CS_PLANKS")            # roof
    walls += "".join(box(8 + i * 16, 192, 0, 24 + i * 16, 256, 8 * (i + 1), "CS_CONC") for i in range(15)) + box(248, 200, 0, 312, 256, 136, "CS_CONC")
    walls += box(248, 192, 0, 256, 200, 136, "CS_CONC")
    walls += ramp(0, 248, 192, 256, 0, 136, "CLIP")                                   # smooth way over the steps
    out = walls
    detail = entity("func_detail", box(180, 130, 8, 228, 168, 48, "CS_CRATE"))
    detail += entity("func_detail_round", box(-64, -64, 0, -32, -32, 128, "CS_METAL"))
    detail += entity("func_detail_round", box(-64, 60, 0, -32, 188, 128, "CS_METAL"), _round="arch", _round_wall=16)
    detail += entity("func_wall", box(300, 0, 0, 302, 128, 96, "{CS_FENCE", 1), rendermode=4, renderamt=255)
    detail += entity("func_illusionary", box(97, 6, 8, 159, 8, 104, "CS_GREEN"))
    lamps = entity("light", origin="128 96 100", _light="255 206 146 300") + entity("env_cubemap", origin="128 96 72")
    return out, detail, lamps


def test_map():
    walls, detail, lamps = shed()
    room = box(-1024, -1024, -16, 1536, 1024, 0, "CS_FLOOR", 1) + box(-1024, -1024, 768, 1536, 1024, 784, "SKY")
    room += box(-1040, -1024, 0, -1024, 1024, 768, "SKY") + box(1536, -1024, 0, 1552, 1024, 768, "SKY")
    room += box(-1024, -1040, 0, 1536, -1024, 768, "SKY") + box(-1024, 1024, 0, 1536, 1040, 768, "SKY")
    out = entity("worldspawn", room + walls, mapversion=220, wad="coldstart.wad;zhlt.wad", skyname="cs_dusk", MaxRange=8192) + detail + lamps
    model = dict(model="models/shed.mdl", spawnflags=64)
    # the origin of the model is the corner of the building
    out += entity("env_static", origin="640 0 0", angles="0 0 0", scale="1.0", **model) + lamps.replace("128 96", "768 96")
    out += entity("env_static", origin="-300 -500 0", angles="0 90 0", scale="1.0", **model)
    out += entity("env_static", origin="700 -700 0", angles="0 30 0", scale="0.5", **model)
    out += entity("light_environment", origin="0 0 700", _light="255 236 210 160", angles="0 35 0", pitch=-45, _diffuse_light="150 170 200 90")
    return out + entity("info_player_start", origin="300 -300 40", angle=90)


walls, detail, lamps = shed()
(HERE / "shed.map").write_text("{\n\"classname\" \"worldspawn\"\n" + WAD + walls + "}\n" + detail + lamps)
(HERE / "map2mdl_test.map").write_text(test_map())
