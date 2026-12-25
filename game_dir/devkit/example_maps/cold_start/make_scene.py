#!/usr/bin/env python3
# Copyright (C) 2026 PrimeXT contributors
# SPDX-License-Identifier: GPL-3.0-or-later
"""Buildings, props, lights and people of the example map cold_start.

make_scene.py heights.csv out.map    (heights.csv comes from "pxterrain heights terrain.json")
"""
import itertools
import math
import random
import sys

CELL, MIN, COUNT = 96, -3072, 64
FLOOR, CEILING = -256, -112
heights = {}
rnd = random.Random(12)


def ground(x, y):
	gx, gy = (x - MIN) / CELL, (y - MIN) / CELL
	i, j = min(max(int(gx), 0), COUNT - 1), min(max(int(gy), 0), COUNT - 1)
	u, v = gx - i, gy - j
	a, b, c, d = (heights[i + p, j + q] for p, q in ((0, 0), (1, 0), (1, 1), (0, 1)))
	return a + (b - a) * u + (c - b) * v if u >= v else a + (d - a) * v + (c - d) * u


# vectors
def add(a, b, s=1.0): return tuple(p + q * s for p, q in zip(a, b))
def sub(a, b): return tuple(p - q for p, q in zip(a, b))
def dot(a, b): return sum(p * q for p, q in zip(a, b))
def cross(a, b): return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
def length(a): return math.sqrt(dot(a, a))
def unit(a): return tuple(p / length(a) for p in a)


def number(v):
	return f"{v:.3f}".rstrip("0").rstrip(".") if v % 1 else str(int(v))


def axes(n):
	"""Texture directions for a face, along the edges of the brush where it is upright."""
	if abs(n[2]) > 0.8:
		return (1, 0, 0), (0, -1, 0)
	s = unit(cross((0, 0, 1), n))
	return s, unit(cross(s, n))


def hull(points, texture, scale=1.0, faces=None, fit=False):
	"""Convex brush around the points. faces: [(direction, texture)], fit: one picture per face."""
	mid = tuple(sum(p[i] for p in points) / len(points) for i in range(3))
	planes, out = [], []
	for a, b, c in itertools.combinations(points, 3):
		n = cross(sub(a, b), sub(c, b))
		if length(n) < 0.05:
			continue
		n = unit(n)
		if dot(n, sub(mid, b)) > 0:
			n, a, c = tuple(-p for p in n), c, a
		d = dot(n, b)
		if any(dot(n, p) > d + 0.04 for p in points) or any(dot(n, q) > 0.9998 and abs(d - e) < 0.1 for q, e in planes):
			continue
		planes.append((n, d))
		tex = texture
		for direction, other in faces or ():
			if dot(n, direction) > 0.9:
				tex = other
		s, t = axes(n)
		on = [p for p in points if abs(dot(n, p) - d) < 0.05]
		us, vs = [dot(s, p) for p in on], [dot(t, p) for p in on]
		if fit and tex != "NULL":
			size = SIZES.get(tex.lower(), 128)
			su, sv = (max(us) - min(us)) / size, (max(vs) - min(vs)) / size
			ou, ov = -min(us) / su % size, -min(vs) / sv % size
		else:
			su = sv = scale
			ou = ov = 0
		text = " ".join("( %s )" % " ".join(number(v) for v in p) for p in (a, b, c))
		ax = " ".join("[ %s ]" % " ".join(number(round(v, 5)) for v in (*w, o)) for w, o in ((s, ou), (t, ov)))
		out.append(f"{text} {tex.upper()} {ax} 0 {su:.4g} {sv:.4g}")
	return "{\n" + "\n".join(out) + "\n}\n"


SIZES = {"cs_radio": 256, "cs_lampwarm": 64, "cs_lampwhite": 64, "cs_lampred": 64}


def box(x0, y0, z0, x1, y1, z1, texture, scale=1.0, faces=None, fit=False, turn=0.0):
	cx, cy, c, s = (x0 + x1) / 2, (y0 + y1) / 2, math.cos(math.radians(turn)), math.sin(math.radians(turn))
	pts = []
	for x, y, z in itertools.product((x0, x1), (y0, y1), (z0, z1)):
		dx, dy = x - cx, y - cy
		pts.append((cx + dx * c - dy * s, cy + dx * s + dy * c, z) if turn else (x, y, z))
	return hull(pts, texture, scale, faces, fit)


def rod(a, b, width, texture, scale=0.5, height=None):
	"""Beam between two points."""
	d = unit(sub(b, a))
	side = unit(cross(d, (0, 0, 1))) if abs(d[2]) < 0.95 else (1, 0, 0)
	up = cross(side, d)
	w, h = width / 2, (height or width) / 2
	return hull([add(add(p, side, i * w), up, j * h) for p in (a, b) for i in (-1, 1) for j in (-1, 1)], texture, scale)


def cable(points, width=5):
	return "".join(rod(a, b, width, "CS_CABLE") for a, b in zip(points, points[1:]))


world, details, entities = [], [], []


def detail(*brushes, **keys):
	details.append(entity("func_detail", brushes, **keys))


def entity(name, brushes=(), **keys):
	text = "".join(f'"{k.rstrip("_") if k.endswith("__") else k}" "{v}"\n' for k, v in keys.items())
	return "{\n" + f'"classname" "{name}"\n' + text + "".join(brushes) + "}\n"


def point(name, x, y, z, **keys):
	entities.append(entity(name, origin=f"{x:.0f} {y:.0f} {z:.0f}", **keys))


def light(x, y, z, color, amount, **keys):
	point("light", x, y, z, _light=f"{color} {amount * BRIGHT:.0f}", **keys)


def spot(x, y, z, color, amount, yaw=0, pitch=-90, inner=35, outer=65):
	point("light_spot", x, y, z, _light=f"{color} {amount}", angles=f"0 {yaw} 0", pitch=pitch, _cone=inner, _cone2=outer)


def glow(x, y, z, color, scale, amount=110):
	point("env_glow", x, y, z, model="sprites/glow01.spr", rendermode=3, rendercolor=color, renderamt=amount, scale=scale)


BRIGHT = 12
WARM, WHITE = "255 206 146", "214 228 255"

# underground: rooms with their own walls, openings are (side, from, to, bottom, top)


def room(x0, y0, z0, x1, y1, z1, openings=(), wall="CS_CONCWALL", floor="CS_FLOOR", ceiling="CS_CONC", t=16):
	world.append(box(x0 - t, y0 - t, z0 - t, x1 + t, y1 + t, z0, floor, faces=[((0, 0, -1), "NULL")]))
	if ceiling:
		world.append(box(x0 - t, y0 - t, z1, x1 + t, y1 + t, z1 + t, ceiling, faces=[((0, 0, 1), "NULL")]))
	for side in "wesn":
		along = (y0, y1) if side in "we" else (x0 - t, x1 + t)
		out = {"w": (-1, 0, 0), "e": (1, 0, 0), "s": (0, -1, 0), "n": (0, 1, 0)}[side]
		pieces, at = [], along[0]
		for _, a, b, lo, hi in sorted(o for o in openings if o[0] == side):
			pieces += [(at, a, z0, z1), (a, b, z0, lo), (a, b, hi, z1)]
			at = b
		pieces.append((at, along[1], z0, z1))
		for a, b, lo, hi in pieces:
			if b <= a or hi <= lo:
				continue
			spans = {"w": (x0 - t, a, x0, b), "e": (x1, a, x1 + t, b), "s": (a, y0 - t, b, y0), "n": (a, y1, b, y1 + t)}[side]
			world.append(box(spans[0], spans[1], lo, spans[2], spans[3], hi, wall, faces=[(out, "NULL")]))


def ceiling_lamp(x, y, z, amount=70, color=WARM, texture="CS_LAMPWARM", turn=False):
	w, d = (12, 32) if turn else (32, 12)
	detail(box(x - w, y - d, z - 6, x + w, y + d, z, "CS_METAL", 0.5, [((0, 0, -1), texture)], True))
	light(x, y, z - 14, color, amount)


PY = -1008  # middle of the entrance


def underground():
	room(1728, PY - 96, 0, 2288, PY + 96, 160, [("w", PY - 96, PY + 96, 0, 160), ("e", PY - 96, PY + 96, 0, 160)])
	# stairwell: 16 steps to the south
	room(2320, -1488, FLOOR, 2496, PY + 96, 160, [("w", PY - 96, PY + 96, 0, 160), ("s", 2352, 2464, FLOOR, FLOOR + 120)])
	world.append(box(2304, PY - 96, -16, 2320, PY + 96, 0, "CS_FLOOR"))
	world.append(box(2320, PY - 96, FLOOR, 2496, PY + 96, 0, "CS_FLOOR"))
	for i in range(1, 16):
		y = PY - 96 - i * 24
		world.append(box(2320, y, FLOOR, 2496, y + 24, -i * 16, "CS_FLOOR", faces=[((0, -1, 0), "CS_CONC")]))
	corridor = [("n", 2352, 2464, FLOOR, FLOOR + 120), ("s", 1700, 1796, FLOOR, FLOOR + 112), ("n", 2600, 2680, FLOOR, FLOOR + 112), ("e", -1664, -1568, FLOOR, FLOOR + 112)]
	room(1520, -1712, FLOOR, 2752, -1520, CEILING, corridor)
	room(1600, -2100, FLOOR, 2050, -1744, CEILING, [("n", 1700, 1796, FLOOR, FLOOR + 112)])
	room(2560, -1488, FLOOR, 2752, -1270, CEILING, [("s", 2600, 2680, FLOOR, FLOOR + 112)])
	room(2784, -1900, FLOOR, 3040, -1400, CEILING, [("w", -1664, -1568, FLOOR, FLOOR + 112)])

	# frame inside the tunnel, as in the drawing
	for a, b in ((-96, -72), (72, 96)):
		detail(box(1840, PY + a, 0, 1872, PY + b, 160, "CS_CONC"))
	detail(box(1840, PY - 72, 132, 1872, PY + 72, 160, "CS_CONC"))
	ceiling_lamp(2060, PY, 160, 110, turn=True)
	ceiling_lamp(2408, -1100, 160, 130)
	ceiling_lamp(2408, -1420, 160, 120)
	for x in (1620, 1900, 2180, 2600):
		ceiling_lamp(x, -1616, CEILING, 60)
	ceiling_lamp(1750, -1920, CEILING, 60, WHITE, "CS_LAMPWHITE")
	ceiling_lamp(1920, -1920, CEILING, 60, WHITE, "CS_LAMPWHITE")
	ceiling_lamp(2656, -1380, CEILING, 55)
	ceiling_lamp(2912, -1530, CEILING, 65)
	ceiling_lamp(2912, -1780, CEILING, 65)

	# generators with exhaust pipes
	for y in (-1870, -2000):
		detail(box(1640, y - 40, FLOOR, 1800, y + 40, FLOOR + 12, "CS_CONC"), box(1650, y - 30, FLOOR + 12, 1750, y + 30, FLOOR + 66, "CS_GREEN", fit=True),
			box(1750, y - 22, FLOOR + 12, 1790, y + 22, FLOOR + 52, "CS_METAL"), box(1756, y - 6, FLOOR + 52, 1768, y + 6, CEILING, "CS_RUST"))
	detail(box(1980, -2060, FLOOR, 2050, -1980, FLOOR + 80, "CS_METAL", faces=[((-1, 0, 0), "CS_RADIO")], fit=True))
	light(1965, -2020, FLOOR + 50, "255 210 150", 12)
	# pipes along the corridor
	for z, w in ((CEILING - 14, 12), (CEILING - 28, 8)):
		detail(rod((1520, -1702, z), (2752, -1702, z), w, "CS_RUST"))
	for x, y, s in ((2580, -1300, 40), (2624, -1296, 32), (2730, -1310, 36), (2820, -1430, 48), (2872, -1424, 40), (2820, -1480, 40), (3010, -1870, 48), (2960, -1874, 40), (3008, -1816, 40), (2820, -1868, 48)):
		detail(box(x - s / 2, y - s / 2, FLOOR, x + s / 2, y + s / 2, FLOOR + s, "CS_CRATE", fit=True))
	detail(box(2814, -1448, FLOOR + 48, 2850, -1412, FLOOR + 84, "CS_GREEN", fit=True))
	point("item_battery", 2656, -1330, FLOOR + 8)
	point("item_healthkit", 2690, -1330, FLOOR + 8)
	# closed door to the next part
	detail(box(3032, -1680, FLOOR, 3040, -1584, FLOOR + 112, "CS_DOOR", fit=True), box(3032, -1692, FLOOR, 3040, -1680, FLOOR + 124, "CS_YELLOW"),
		box(3032, -1584, FLOOR, 3040, -1572, FLOOR + 124, "CS_YELLOW"), box(3032, -1680, FLOOR + 112, 3040, -1584, FLOOR + 124, "CS_YELLOW"))
	detail(box(3034, -1640, FLOOR + 130, 3040, -1624, FLOOR + 138, "CS_METAL", 0.5, [((-1, 0, 0), "CS_LAMPRED")], True))
	light(3020, -1632, FLOOR + 130, "255 40 24", 25)


def portal():
	front, back, top = 1656, 1760, 262
	for s in (-1, 1):
		def y(v): return PY + s * v
		# front that leans back, outer edge sloped
		detail(hull([(front, y(96), -16), (front, y(236), -16), (back, y(96), -16), (back, y(270), -16), (front + 40, y(96), top), (front + 40, y(170), top), (back, y(96), top), (back, y(200), top)], "CS_CONC"))
		# retaining wall that runs out into the ground
		detail(hull([(front + 20, y(232), -40), (front + 20, y(272), -40), (1330, y(262), -40), (1330, y(286), -40), (front + 20, y(238), 190), (front + 20, y(272), 190), (1330, y(262), 26), (1330, y(286), 26)], "CS_CONCWALL"))
	detail(hull([(front + 24, PY - 96, 160), (front + 24, PY + 96, 160), (back, PY - 96, 160), (back, PY + 96, 160), (front + 40, PY - 96, top), (front + 40, PY + 96, top), (back, PY - 96, top), (back, PY + 96, top)], "CS_CONC"))
	detail(box(1656, PY - 120, top - 6, 1770, PY + 120, top + 14, "CS_CONC"))
	world.append(box(1640, PY - 96, -24, 1728, PY + 96, 0.0, "CS_FLOOR"))
	detail(box(1664, PY - 30, 176, 1690, PY + 30, 196, "CS_METAL", 0.5, [((-1, 0, 0), "CS_LAMPWARM")], True))
	light(1640, PY, 176, WARM, 170)
	light(1790, PY, 140, WARM, 90)
	glow(1654, PY, 186, "255 200 120", 0.8)
	x, y = 1610, PY + 190
	detail(box(x - 34, y - 34, 0, x + 34, y + 34, 62, "CS_CRATE", fit=True))
	detail(box(x - 74, y - 6, 0, x - 38, y + 30, 36, "CS_GREEN", fit=True))


def dish(cx, cy, cz, radius, yaw, pitch, seed, hole):
	"""Broken radar dish. hole is the turned range without panels, in parts of 24."""
	r = random.Random(seed)
	f, rings, sectors = radius * 0.62, 5, 24
	d = (math.cos(math.radians(yaw)) * math.cos(math.radians(pitch)), math.sin(math.radians(yaw)) * math.cos(math.radians(pitch)), math.sin(math.radians(pitch)))
	s = unit(cross((0, 0, 1), d))
	u = cross(d, s)

	def at(rr, a, back=0.0):
		t = a * math.tau / sectors
		p = add(add((cx, cy, cz), s, math.cos(t) * rr), u, math.sin(t) * rr)
		return add(p, d, rr * rr / (4 * f) - back)

	radii = [radius * (0.12 + 0.88 * i / rings) for i in range(rings + 1)]
	panels, frame = [], []
	for i, k in itertools.product(range(rings), range(sectors)):
		inside = (k - hole[0]) % sectors < hole[1]
		if inside and (i >= 2 or r.random() < 0.4) or not inside and i == rings - 1 and r.random() < 0.16:
			continue
		corners = [at(radii[i], k), at(radii[i + 1], k), at(radii[i + 1], k + 1), at(radii[i], k + 1)]
		n = unit(cross(sub(corners[1], corners[0]), sub(corners[3], corners[0])))
		panels.append(hull(corners + [add(c, n, 5) for c in corners], "CS_DISH", 1.0, fit=True))
	for k in range(0, sectors, 2):
		if (k - hole[0]) % sectors < hole[1] and r.random() < 0.25:
			continue
		for i in range(rings):
			if (k - hole[0]) % sectors < hole[1] and i == rings - 1 and r.random() < 0.4:
				break
			frame.append(rod(at(radii[i], k, 9), at(radii[i + 1], k, 9), 7, "CS_RUST"))
	for k in range(sectors):
		if r.random() < 0.85:
			frame.append(rod(at(radii[-1], k, 6), at(radii[-1], k + 1, 6), 7, "CS_RUST"))
		if r.random() < 0.9:
			frame.append(rod(at(radii[3], k, 9), at(radii[3], k + 1, 9), 6, "CS_RUST"))
	focus = add((cx, cy, cz), d, f * 0.95)
	for k in (3, 11, 19):
		frame.append(rod(at(radii[3], k), focus, 6, "CS_RUST"))
	frame.append(rod(add(focus, d, -14), add(focus, d, 14), 34, "CS_METAL"))
	hub = add((cx, cy, cz), d, -radius * 0.16)
	frame.append(rod(hub, (cx, cy, cz), radius * 0.3, "CS_METAL", 1))
	detail(*panels, zhlt_noclip=1)
	detail(*frame, zhlt_noclip=1)
	return hub


def dish_station(x, y, size, high, radius, yaw, pitch, seed, hole):
	z = ground(x, y)
	h = size / 2
	detail(box(x - h, y - h, z - 90, x + h, y + h, z + high, "CS_CONC"), box(x - h - 14, y - h - 14, z + high, x + h + 14, y + h + 14, z + high + 14, "CS_CONC"))
	top = z + high + 14
	detail(*[rod((x + a * (h + 6), y + b * (h + 6), top), (x + a * (h + 6), y + b * (h + 6), top + 38), 4, "CS_RUST") for a, b in ((-1, -1), (-1, 0), (-1, 1), (0, 1), (1, 1), (1, 0), (1, -1), (0, -1))],
		*[rod((x + a[0] * (h + 6), y + a[1] * (h + 6), top + q), (x + b[0] * (h + 6), y + b[1] * (h + 6), top + q), 4, "CS_RUST") for a, b in (((-1, -1), (-1, 1)), ((-1, 1), (1, 1)), ((1, 1), (1, -1)), ((1, -1), (-1, -1))) for q in (20, 38)])
	# tapered foot with a fork that holds the dish
	w = size * 0.27
	foot = top + radius * 0.42
	detail(hull([(x + a * w, y + b * w, top) for a in (-1, 1) for b in (-1, 1)] + [(x + a * w * 0.6, y + b * w * 0.6, foot) for a in (-1, 1) for b in (-1, 1)], "CS_CONC"))
	center = (x + math.cos(math.radians(yaw)) * radius * 0.16, y + math.sin(math.radians(yaw)) * radius * 0.16, foot + radius * 0.42)
	hub = dish(*center, radius, yaw, pitch, seed, hole)
	for a in (-1, 1):
		side = (-math.sin(math.radians(yaw)) * a * w * 0.5, math.cos(math.radians(yaw)) * a * w * 0.5)
		detail(rod((x + side[0], y + side[1], foot - 4), (hub[0] + side[0] * 0.8, hub[1] + side[1] * 0.8, hub[2]), 18, "CS_RUST"))
	# door and lamp towards the road
	detail(box(x - 26, y - h - 4, z - 4, x + 26, y - h, z + 96, "CS_DOOR", fit=True))
	detail(box(x - 20, y - h - 18, z + 116, x + 20, y - h, z + 126, "CS_METAL", 0.5, [((0, 0, -1), "CS_LAMPWARM"), ((0, -1, 0), "CS_LAMPWARM")], True))
	light(x, y - h - 28, z + 106, WARM, 130)
	glow(x, y - h - 24, z + 118, "255 200 120", 0.6)
	light(x - h - 30, y, z + 60, WARM, 60)


def tower(x, y):
	z = ground(x, y)
	detail(box(x - 52, y - 52, z - 60, x + 52, y + 52, z + 190, "CS_CONC"), box(x - 84, y - 84, z + 190, x + 84, y + 84, z + 200, "CS_CONC"))
	for a, b in itertools.product((-1, 1), repeat=2):
		detail(box(x + a * 50 - 6, y + b * 50 - 6, z + 200, x + a * 50 + 6, y + b * 50 + 6, z + 284, "CS_CONC"), rod((x + a * 80, y + b * 80, z + 200), (x + a * 80, y + b * 80, z + 236), 4, "CS_RUST"))
	for s in (-1, 1):
		detail(box(x - 50, y + s * 50 - 5, z + 200, x + 50, y + s * 50 + 5, z + 236, "CS_CONC"), box(x + s * 50 - 5, y - 45, z + 200, x + s * 50 + 5, y + 45, z + 236, "CS_CONC"),
			rod((x - 80, y + s * 80, z + 236), (x + 80, y + s * 80, z + 236), 4, "CS_RUST"), rod((x + s * 80, y - 80, z + 236), (x + s * 80, y + 80, z + 236), 4, "CS_RUST"))
	detail(hull([(x + a * 84, y + b * 84, z + 284) for a in (-1, 1) for b in (-1, 1)] + [(x + a * 84, y + b * 84, z + 290) for a in (-1, 1) for b in (-1, 1)] + [(x, y, z + 326)], "CS_RUST"))
	detail(box(x - 16, y - 16, z + 276, x + 16, y + 16, z + 284, "CS_METAL", 0.5, [((0, 0, -1), "CS_LAMPWARM")], True))
	light(x, y, z + 264, WARM, 110)
	light(x - 80, y, z + 90, WARM, 60)
	glow(x, y, z + 262, "255 200 120", 0.5)


def hedgehog(x, y, size=62):
	z = ground(x, y) + size * 0.52
	turn = rnd.uniform(0, math.pi)
	beams = []
	for i in range(3):
		a = turn + i * math.tau / 3
		d = (math.cos(a) * 0.77, math.sin(a) * 0.77, 0.64)
		c = (x + math.cos(a + 1.6) * 5, y + math.sin(a + 1.6) * 5, z)
		beams.append(rod(add(c, d, -size), add(c, d, size), 13, "CS_RUST"))
	detail(*beams)


def barrier(x, y, turn, size=76):
	z = ground(x, y) - 4
	c, s = math.cos(math.radians(turn)), math.sin(math.radians(turn))
	def p(a, b, h): return (x + a * c - b * s, y + a * s + b * c, z + h)
	detail(hull([p(a * size, b * 19, h) for a in (-1, 1) for b in (-1, 1) for h in (0, 10)] + [p(a * size, b * 9, 34) for a in (-1, 1) for b in (-1, 1)], "CS_CONC"),
		hull([p(a * size, b * 9, 34) for a in (-1, 1) for b in (-1, 1)] + [p(a * size, b * 6, 58) for a in (-1, 1) for b in (-1, 1)], "CS_CONC"))


def wall_line(points, high, broken, seed):
	"""Concrete wall that follows the ground, with broken parts."""
	r = random.Random(seed)
	for a, b in zip(points, points[1:]):
		n = max(round(math.dist(a, b) / 150), 1)
		for i in range(n):
			p, q = ((a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t) for t in (i / n, (i + 1) / n))
			if r.random() < broken * 0.4:
				continue
			d = unit((q[0] - p[0], q[1] - p[1], 0))
			side = (-d[1] * 7, d[0] * 7, 0)
			low = min(ground(*p), ground(*q)) - 40
			tops = [ground(*v) + high * (r.uniform(0.35, 1) if r.random() < broken else 1) for v in (p, q)]
			detail(hull([add((v[0], v[1], h), side, k) for v, t in ((p, tops[0]), (q, tops[1])) for h in (low, t) for k in (-1, 1)], "CS_CONCWALL"))
			detail(box(p[0] - 11, p[1] - 11, low, p[0] + 11, p[1] + 11, tops[0] + 10, "CS_CONC", turn=math.degrees(math.atan2(d[1], d[0]))))


def fence_line(points, high=110):
	brushes = []
	for a, b in zip(points, points[1:]):
		n = max(round(math.dist(a, b) / 128), 1)
		for i in range(n):
			p, q = ((a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t) for t in (i / n, (i + 1) / n))
			d = unit((q[0] - p[0], q[1] - p[1], 0))
			side = (-d[1] * 0.5, d[0] * 0.5, 0)
			zp, zq = ground(*p), ground(*q)
			ends = [(0, 0, 1), (0, 0, -1), d, tuple(-v for v in d)]
			brushes.append(hull([add((v[0], v[1], h), side, k) for v, z in ((p, zp), (q, zq)) for h in (z - 6, z + high) for k in (-1, 1)], "{CS_FENCE", 1, [(e, "NULL") for e in ends]))
			detail(rod((*p, zp - 20), (*p, zp + high + 6), 6, "CS_RUST"), rod((*p, zp + high), (*q, zq + high), 4, "CS_RUST"))
	entities.append(entity("func_wall", brushes, rendermode=4, renderamt=255))


def ruin(x, y, w, d, high, seed):
	r = random.Random(seed)
	z = ground(x, y)
	for i in range(4):
		for j in range(2):
			x0, y0 = x + i * w / 4, y + j * d / 2
			detail(box(x0, y0, z - 80, x0 + w / 4, y0 + d / 2, z + high * r.uniform(0.35, 1), "CS_CONCWALL"))


def sandbags(x, y, turn, count, rows):
	c, s = math.cos(math.radians(turn)), math.sin(math.radians(turn))
	for row in range(rows):
		brushes = []
		for i in range(count - row % 2):
			a = (i + (row % 2) / 2) * 38 + rnd.uniform(-2, 2)
			cx, cy, z = x + a * c, y + a * s, ground(x + a * c, y + a * s) + row * 13 - 2
			pts = []
			for u, v, h in ((19, 11, 3), (19, 11, 9), (14, 8, 14), (14, 8, 0)):
				pts += [(cx + p * u * c - q * v * s, cy + p * u * s + q * v * c, z + h) for p in (-1, 1) for q in (-1, 1)]
			brushes.append(hull(pts, "CS_SAND", 0.5))
		detail(*brushes)


def camp(x, y):
	z = 8
	# net on four posts, sagging in the middle
	corners = [(x - 110, y - 90, z + 128), (x + 110, y - 90, z + 118), (x + 110, y + 90, z + 112), (x - 110, y + 90, z + 122)]
	for p in corners:
		detail(rod((p[0], p[1], z - 10), p, 6, "CS_PLANKS"))
	n, net = 6, []
	def sag(i, j):
		u, v = i / n, j / n
		h = (corners[0][2] * (1 - u) + corners[1][2] * u) * (1 - v) + (corners[3][2] * (1 - u) + corners[2][2] * u) * v
		return (x - 122 + 244 * u, y - 102 + 204 * v, round(h - 26 * math.sin(u * math.pi) * math.sin(v * math.pi)))
	for i, j in itertools.product(range(n), repeat=2):
		a, b, c, d = sag(i, j), sag(i + 1, j), sag(i + 1, j + 1), sag(i, j + 1)
		for t in ((a, b, c), (a, c, d)):
			mid = [((t[k][0] + t[(k + 1) % 3][0]) / 2 - sum(p[0] for p in t) / 3, (t[k][1] + t[(k + 1) % 3][1]) / 2 - sum(p[1] for p in t) / 3) for k in range(3)]
			net.append(hull(list(t) + [add(p, (0, 0, 1)) for p in t], "{CS_NET", 1, [(unit((*m, 0)), "NULL") for m in mid]))
	entities.append(entity("func_illusionary", net, rendermode=4, renderamt=255))
	# table made of crates with radio and battery
	detail(box(x - 20, y + 10, z, x + 44, y + 50, z + 34, "CS_CRATE", fit=True))
	detail(box(x - 14, y + 20, z + 34, x + 16, y + 40, z + 48, "CS_METAL", 0.5, [((0, -1, 0), "CS_RADIO")], True))
	detail(box(x + 24, y + 22, z + 34, x + 40, y + 36, z + 46, "CS_METAL", 0.5), box(x + 27, y + 27, z + 46, x + 30, y + 30, z + 48, "CS_RED", 0.5), box(x + 34, y + 27, z + 46, x + 37, y + 30, z + 48, "CS_CABLE", 0.5))
	detail(cable([(x + 28.5, y + 28.5, z + 48), (x + 24, y + 32, z + 54), (x + 14, y + 36, z + 50), (x + 6, y + 38, z + 44)], 1.5))
	for a, b, s, t in ((-90, 40, 40, "CS_GREEN"), (-86, -10, 34, "CS_GREEN"), (-90, 42, 0, ""), (80, 58, 36, "CS_CRATE")):
		if s:
			detail(box(x + a - s / 2, y + b - s / 2, z - 2, x + a + s / 2, y + b + s / 2, z + s * 0.8, t, fit=True, turn=rnd.uniform(-12, 12)))
	sandbags(x - 90, y + 110, 0, 6, 4)
	sandbags(x + 136, y - 60, 90, 5, 3)
	# lamp under the net
	detail(rod((x + 60, y + 20, z + 96), (x + 60, y + 20, z + 120), 2, "CS_CABLE"), box(x + 55, y + 15, z + 82, x + 65, y + 25, z + 96, "CS_LAMPWARM", fit=True), box(x + 53, y + 13, z + 96, x + 67, y + 27, z + 99, "CS_METAL", 0.5))
	light(x + 60, y + 20, z + 74, WARM, 75)
	glow(x + 60, y + 20, z + 89, "255 200 120", 0.4)
	# antenna with guy wires
	ax, ay = x - 200, y + 60
	az = ground(ax, ay)
	antenna = [rod((ax, ay, az - 10), (ax, ay, az + 260), 6, "CS_RUST"), rod((ax - 46, ay - 24, az + 236), (ax + 46, ay + 24, az + 250), 3, "CS_METAL")]
	for i in range(-3, 4):
		antenna.append(rod((ax + i * 14 + 8, ay + i * 7 - 16, az + 243 + i * 2), (ax + i * 14 - 8, ay + i * 7 + 16, az + 243 + i * 2), 2, "CS_METAL"))
	for k in range(3):
		a = k * math.tau / 3 + 0.4
		ex, ey = ax + math.cos(a) * 110, ay + math.sin(a) * 110
		ez = ground(ex, ey)
		antenna += [rod((ex, ey, ez), (ax, ay, az + 170), 1.5, "CS_CABLE"), box(ex - 10, ey - 10, ez - 10, ex + 10, ey + 10, ez + 12, "CS_CONC")]
	detail(*antenna, zhlt_noclip=1)
	# generator, cables and work light
	gx, gy = x + 210, y + 30
	gz = ground(gx, gy)
	detail(box(gx - 26, gy - 16, gz + 4, gx + 26, gy + 16, gz + 34, "CS_METAL", 0.5))
	detail(*[rod((gx + a * 30, gy + b * 20, gz), (gx + a * 30, gy + b * 20, gz + 42), 3, "CS_RED") for a in (-1, 1) for b in (-1, 1)], *[rod((gx - 30, gy + b * 20, gz + q), (gx + 30, gy + b * 20, gz + q), 3, "CS_RED") for b in (-1, 1) for q in (4, 42)],
		*[rod((gx + a * 30, gy - 20, gz + 42), (gx + a * 30, gy + 20, gz + 42), 3, "CS_RED") for a in (-1, 1)])
	def lay(points): return cable([(px, py, ground(px, py) + 3) for px, py in points], 4)
	detail(lay([(x + 44, y + 40), (x + 90, y + 62), (x + 130, y + 90), (x + 170, y + 60), (gx - 24, gy)]), lay([(x - 10, y + 52), (x - 60, y + 80), (x - 130, y + 92), (ax + 8, ay)]), zhlt_noclip=1)
	wire = [(gx + 26, gy)] + [(gx + 26 + (1560 - gx) * t, gy + (PY - 130 - gy) * t + 34 * math.sin(t * 9)) for t in (i / 12 for i in range(1, 13))]
	detail(lay(wire), zhlt_noclip=1)
	work_light(x + 285, y + 120, 250)


def work_light(x, y, yaw, amount=160):
	z = ground(x, y)
	c, s = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
	detail(*[rod((x + math.cos(a) * 22, y + math.sin(a) * 22, z), (x, y, z + 44), 3, "CS_YELLOW") for a in (0.3, 2.4, 4.5)], rod((x, y, z + 44), (x, y, z + 72), 3, "CS_YELLOW"), zhlt_noclip=1)
	detail(box(x - 5, y - 13, z + 72, x + 5, y + 13, z + 92, "CS_YELLOW", 0.5, [((c, s, 0), "CS_LAMPWARM")], True, yaw))
	light(x + c * 16, y + s * 16, z + 82, WARM, amount)
	glow(x + c * 9, y + s * 9, z + 82, "255 200 120", 0.5)


def surface():
	dish_station(-620, 420, 300, 170, 250, -60, 38, 3, (2, 9))
	dish_station(1900, 2060, 320, 120, 270, 215, 30, 5, (20, 10))
	tower(2208, -430)
	wall_line([(-330, 640), (-420, 1300), (-150, 1950), (500, 2200), (1200, 2300), (1700, 2250)], 90, 0.35, 1)
	wall_line([(2120, 1850), (2350, 1200), (2300, 500), (2130, 0)], 90, 0.3, 2)
	wall_line([(-2650, -1500), (-2650, -900), (-2300, -500)], 100, 0.5, 3)
	fence_line([(2300, -430), (2560, -330), (2840, -360)])
	fence_line([(-2700, -2350), (-2100, -2350), (-1500, -2150), (-900, -2060)])
	ruin(-700, 1500, 420, 260, 330, 4)
	ruin(-360, 2200, 300, 200, 420, 6)
	ruin(-2250, -700, 340, 220, 190, 8)
	for x, y in ((200, -420), (640, -330), (1040, -420), (-450, -260), (1460, -480), (1180, -700), (-1200, -900), (-60, -760)):
		hedgehog(x, y)
	for x, y, t in ((1000, -860, 12), (1180, -820, 4), (1360, -800, -4), (300, -1010, 24), (100, -1100, 20), (-900, -1300, 60), (-1600, -1450, 15), (820, -1310, 20)):
		barrier(x, y, t)
	# steel plate, half in the ground
	detail(hull([(-330, -1180, ground(-330, -1180) - 40), (-60, -1010, ground(-60, -1010) - 40), (-330, -1180, ground(-330, -1180) + 62), (-60, -1010, ground(-60, -1010) + 24), (-322, -1192, ground(-330, -1180) - 40),
		(-52, -1022, ground(-60, -1010) - 40), (-322, -1192, ground(-330, -1180) + 62), (-52, -1022, ground(-60, -1010) + 24)], "CS_RUST"))
	# concrete pipe, made round by the compiler
	z = ground(-420, -900)
	entities.append(entity("func_detail_round", [box(-500, -950, z - 34, -340, -850, z + 66, "CS_CONC")], _round="pipe", _round_wall=10))
	camp(560, -1560)
	# work at the bottom of the crater
	for x, y, yaw in ((690, 760, 20), (900, 900, 200)):
		work_light(x, y, yaw, 400)
	light(800, 820, ground(800, 820) + 260, "255 200 150", 1500)
	for x, y, color, amount in ((800, 860, "190 170 160", 46), (850, 800, "170 160 160", 36)):
		point("env_smoker", x, y, ground(x, y) + 20, model="sprites/steam1.spr", scale=3, scale_unit_type=1, scale_speed=0.5, dmg_take=0.35, dmg_save=0.6, speed=55, framerate=5, rendermode=5, rendercolor=color, renderamt=amount, spawnflags=1 | 4 | 16)
	for x, y in ((-2350, -1750), (-1350, -1450), (-150, 1900), (1200, 2240), (2280, 600)):
		z = ground(x, y)
		detail(rod((x, y, z - 10), (x, y, z + 130), 6, "CS_RUST"), box(x - 9, y - 9, z + 122, x + 9, y + 9, z + 132, "CS_METAL", 0.5, [((0, 0, -1), "CS_LAMPWARM")], True))
		light(x, y, z + 112, WARM, 120)
		glow(x, y, z + 118, "255 200 120", 0.4)


def people():
	x, y = -2300, -1930
	point("info_player_start", x, y, ground(x, y) + 40, angles="0 14 0")
	places = [("monster_barney", 180, 60), ("monster_scientist", 240, -40), ("monster_barney", 320, 20)]
	for i, (name, dx, dy) in enumerate(places):
		px, py = -260 + dx * 4.4, -1360 + dy + dx * 1.1
		point(name, px, py, ground(px, py) + 4, angles="0 14 0", targetname=f"worker{i}")
		tx, ty = 1760 + i * 60, PY + (i - 1) * 44
		point("scripted_sequence", tx, ty, 4, targetname="walk", m_iszEntity=f"worker{i}", m_fMoveTo=1, m_flRadius=4096, spawnflags=32, angles="0 0 0")
	point("trigger_auto", x, y, ground(x, y) + 60, target="walk", delay=3, spawnflags=1, triggerstate=2)
	point("monster_barney", 1520, PY - 170, 4, angles="0 165 0")
	for i in range(20):
		t = i / 19 * 3.999
		road = [(-2400, -1950), (-1300, -1650), (-200, -1400), (800, -1080), (1500, PY)]
		k = int(t)
		nx, ny = (road[k][j] + (road[k + 1][j] - road[k][j]) * (t - k) for j in (0, 1))
		point("info_node", nx, ny, ground(nx, ny) + 16)
	for nx, ny, nz in ((1720, PY, 16), (2040, PY, 16), (2408, PY, 16), (2408, -1616, FLOOR + 16), (1750, -1616, FLOOR + 16), (1750, -1800, FLOOR + 16), (2640, -1616, FLOOR + 16), (2900, -1616, FLOOR + 16)):
		point("info_node", nx, ny, nz)


def main():
	for line in open(sys.argv[1]):
		x, y, z = (float(v) for v in line.split())
		heights[round((x - MIN) / CELL), round((y - MIN) / CELL)] = z
	underground()
	portal()
	surface()
	people()
	point("light_environment", 0, 0, 900, angles="0 238 0", pitch=-9, _light="255 122 62 260", _diffuse_light="134 112 146 480")
	keys = dict(wad="coldstart.wad;zhlt.wad", skyname="cs_dusk", message="Cold Start", maxrange=16384, fog="86 44 50 5", fog_start=1100, fog_height=260, sky_sun=0, mapversion=220, _format="pxwm")
	with open(sys.argv[2], "w", newline="\n") as f:
		f.write(entity("worldspawn", world, **keys) + "".join(details) + "".join(entities))


main()
