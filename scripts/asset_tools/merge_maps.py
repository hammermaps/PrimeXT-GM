#!/usr/bin/env python3
# Copyright (C) 2026 PrimeXT contributors
# SPDX-License-Identifier: GPL-3.0-or-later
"""Place several Valve 220 .map files side by side in one large .map.

    python3 scripts/asset_tools/merge_maps.py -o big.map c1a0.map c1a1.map ...

Every source map gets its own cell inside the +-32768 world and a closed shell,
so a map with leaks cannot open the whole world. big.json lists the offset and
a view position of every source map. The result exceeds the BSP30 limits quickly
and is meant for pxbsp -format pxwm.
"""

import argparse
import json
import math
import re
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

WORLD_LIMIT = 32000		# leaves room for the shells inside the +-32768 world
SHELL = 16			# thickness of the shell around a source map
PLANE = re.compile(r"\( (\S+) (\S+) (\S+) \) \( (\S+) (\S+) (\S+) \) \( (\S+) (\S+) (\S+) \) (\S+) "
	r"\[ (\S+) (\S+) (\S+) (\S+) \] \[ (\S+) (\S+) (\S+) (\S+) \] (\S+) (\S+) (\S+)(.*)")
PAIR = re.compile(r'"([^"]*)"\s+"([^"]*)"')

# Without --all-entities only things that are visible without game logic remain.
VISUAL = {
	"func_wall", "func_illusionary", "func_breakable", "func_door", "func_door_rotating", "func_water",
	"func_ladder", "func_conveyor", "func_rotating", "func_button", "func_pushable", "func_healthcharger",
	"func_recharge", "func_detail", "func_group", "light", "light_spot", "light_environment", "infodecal",
	"env_sprite", "env_glow", "cycler_sprite", "env_cubemap", "env_dynlight",
}
# compile time entities do not take an edict in the running game
COMPILE_ONLY = {"info_null", "light", "light_spot", "light_environment", "func_detail", "func_group", "infodecal", "env_cubemap", "info_node", "info_node_air"}
# --static turns the opaque ones into world geometry and keeps only these entities
CELL = 256		# grid used to interlock maps
SOLID = {"func_wall", "func_breakable", "func_door", "func_door_rotating", "func_button", "func_pushable",
	"func_healthcharger", "func_recharge", "func_conveyor", "func_rotating", "func_wall_toggle"}
STATIC = {"func_wall", "func_illusionary", "func_water", "func_detail", "func_group", "light", "light_spot",
	"light_environment", "env_cubemap", "env_dynlight"}
# --interactive keeps these in addition to --static: doors, switches and their logic
INTERACTIVE = {"func_door", "func_door_rotating", "func_button", "func_rot_button", "momentary_rot_button",
	"momentary_door", "func_healthcharger", "func_recharge", "func_wall_toggle", "multi_manager", "multisource",
	"trigger_relay", "trigger_once", "trigger_multiple", "trigger_auto", "trigger_counter", "trigger_changetarget",
	"env_global", "button_target", "func_train", "func_tracktrain", "func_trackchange", "func_trackautochange", "func_traincontrols",
	"func_plat", "func_platrot", "func_rotating", "func_pendulum", "path_corner", "path_track", "env_render", "env_shooter", "env_spark", "env_beam",
	"env_laser", "env_explosion", "env_shake", "env_beverage", "env_bubbles", "ambient_generic", "info_target", "trigger_push",
	"trigger_teleport", "info_teleport_destination", "trigger_hurt", "infodecal"}
# ... and these if something can switch them
INTERACTIVE_NAMED = {"env_sprite", "env_glow", "cycler_sprite", "func_breakable", "func_wall", "func_conveyor", "func_pushable",
	"env_funnel", "gibshooter"}
# one per world, or useless without the neighbour maps
SINGLE = {"light_environment", "info_player_start"}
DROPPED = {"trigger_changelevel", "info_landmark", "info_player_deathmatch", "info_player_coop", "trigger_autosave"}
# only these keys refer to entities with a number as name, "1" is a plain value elsewhere
NAME_KEYS = {"targetname", "target", "killtarget", "master", "netname", "parent", "message", "landmark", "m_iszentity", "m_isztarget",
	"triggertarget", "globalname", "entity", "listener", "path"}
LITERAL_KEYS = {"classname", "origin", "angles", "angle", "model", "wad", "skyname"}


def num(value):
	return f"{value:.9g}" if abs(value - round(value)) > 1e-6 else str(int(round(value)))


def parse(path):
	"""Return [(pairs, brushes)], a brush is a list of face tuples."""
	entities, pairs, brushes, brush, depth = [], [], [], [], 0
	for number, line in enumerate(path.read_text(encoding="latin-1").splitlines(), 1):
		line = line.strip()
		if not line or line.startswith("//"):
			continue
		if line == "{":
			depth += 1
			if depth == 1:
				pairs, brushes = [], []
			elif depth == 2:
				brush = []
			else:
				raise ValueError(f"{path}:{number}: patches are not supported")
		elif line == "}":
			depth -= 1
			if depth == 1:
				brushes.append(brush)
			else:
				entities.append((pairs, brushes))
		elif depth == 1:
			match = PAIR.match(line)
			if not match:
				raise ValueError(f"{path}:{number}: bad key: {line}")
			pairs.append(match.groups())
		else:
			match = PLANE.match(line)
			if not match:
				raise ValueError(f"{path}:{number}: not a Valve 220 face: {line}")
			g = match.groups()
			brush.append(([float(v) for v in g[:9]], g[9], [float(v) for v in g[10:18]], [float(v) for v in g[18:21]], g[21]))
	if depth:
		raise ValueError(f"{path}: unexpected end of file")
	return entities


def rename(key, value, names, prefix):
	"""Add the prefix to every reference to an entity of the map."""
	if value in names and (key.lower() in NAME_KEYS or not re.fullmatch(r"[-+.\d\s]*", value)):
		value = prefix + value
	return prefix + key if key.split("#")[0] in names else key, value


def cross(a, b):
	return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def dot(a, b):
	return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def grow_bounds(brush, mins, maxs):
	"""Clip the faces of a brush, the points of a plane may be far outside of it."""
	planes = []
	for points, *_ in brush:
		a, b, c = points[0:3], points[3:6], points[6:9]
		normal = cross([a[i] - b[i] for i in range(3)], [c[i] - b[i] for i in range(3)])
		length = math.sqrt(dot(normal, normal))
		if length:
			normal = tuple(v / length for v in normal)
			planes.append((normal, dot(normal, b)))
	for index, (normal, dist) in enumerate(planes):
		axis = max(range(3), key=lambda i: abs(normal[i]))
		up = (1, 0, 0) if axis == 2 else (0, 0, 1)
		side = cross(up, normal)
		length = math.sqrt(dot(side, side))
		side = [v / length * 65536 for v in side]
		up = [v * 1.0 for v in cross(normal, side)]
		base = [v * dist for v in normal]
		winding = [[base[i] + s * side[i] + t * up[i] for i in range(3)] for s, t in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
		for other, (clip, clip_dist) in enumerate(planes):
			if other == index or not winding:
				continue
			kept = []
			dists = [dot(p, clip) - clip_dist for p in winding]
			for i, point in enumerate(winding):
				j = (i + 1) % len(winding)
				if dists[i] <= 0.01:
					kept.append(point)
				if (dists[i] > 0.01 and dists[j] < -0.01) or (dists[i] < -0.01 and dists[j] > 0.01):
					f = dists[i] / (dists[i] - dists[j])
					kept.append([point[k] + f * (winding[j][k] - point[k]) for k in range(3)])
			winding = kept if len(kept) >= 3 else []
		for point in winding:
			for k in range(3):
				mins[k] = min(mins[k], point[k])
				maxs[k] = max(maxs[k], point[k])


def load(path):
	entities = parse(path)
	boxes = []
	for brush in entities[0][1]:
		mins, maxs = [1e9] * 3, [-1e9] * 3
		grow_bounds(brush, mins, maxs)
		if mins[0] <= maxs[0]:
			boxes.append((mins, maxs))
	mins = [math.floor(min(b[0][i] for b in boxes)) for i in range(3)]
	maxs = [math.ceil(max(b[1][i] for b in boxes)) for i in range(3)]
	return path, entities, mins, maxs, boxes


def pack(maps, gap):
	"""Shelf packing on a grid of 64 units, further floors when one is full."""
	size = {m[0]: [math.ceil((m[3][i] - m[2][i] + 2 * SHELL + gap) / 64) * 64 for i in range(3)] for m in maps}
	order = sorted(maps, key=lambda m: -size[m[0]][1])
	offsets, x, y, z, shelf, floor = {}, 0, 0, 0, 0, 0
	for m in order:
		sx, sy, sz = size[m[0]]
		if x + sx > 2 * WORLD_LIMIT:
			x, y, shelf = 0, y + shelf, 0
		if y + sy > 2 * WORLD_LIMIT:
			x, y, z, shelf, floor = 0, 0, z + floor, 0, 0
		if sx > 2 * WORLD_LIMIT or sy > 2 * WORLD_LIMIT or z + sz > 2 * WORLD_LIMIT:
			return None
		offsets[m[0]] = (x, y, z)
		x, shelf, floor = x + sx, max(shelf, sy), max(floor, sz)
	extent = [max(offsets[m[0]][i] + size[m[0]][i] for m in maps) for i in range(3)]
	center = [math.ceil(v / 128) * 64 for v in extent]
	# whole texels: the offset is a multiple of 16 for every map
	return {m[0]: [round((offsets[m[0]][i] - center[i] + SHELL + gap // 2 - m[2][i]) / 16) * 16 for i in range(3)] for m in maps}


def shape(boxes, margin):
	"""Cells of a map as {(x, y): bits of z}, closed rooms belong to the map."""
	cells = set()
	for mins, maxs in boxes:
		axes = [range(math.floor((mins[i] - margin) / CELL), math.floor((maxs[i] + margin) / CELL) + 1) for i in range(3)]
		cells.update((x, y, z) for x in axes[0] for y in axes[1] for z in axes[2])
	lo = [min(c[i] for c in cells) - 1 for i in range(3)]
	hi = [max(c[i] for c in cells) + 1 for i in range(3)]
	outside, stack = {tuple(lo)}, [tuple(lo)]
	while stack:
		cell = stack.pop()
		for axis in range(3):
			for step in (-1, 1):
				near = cell[:axis] + (cell[axis] + step,) + cell[axis + 1:]
				if lo[axis] <= near[axis] <= hi[axis] and near not in cells and near not in outside:
					outside.add(near)
					stack.append(near)
	columns = {}
	for x in range(lo[0] + 1, hi[0]):
		for y in range(lo[1] + 1, hi[1]):
			bits = sum(1 << (z - lo[2] - 1) for z in range(lo[2] + 1, hi[2]) if (x, y, z) not in outside)
			if bits:
				columns[x - lo[0] - 1, y - lo[1] - 1] = bits
	return columns, [v + 1 for v in lo], [hi[i] - lo[i] - 1 for i in range(3)]


def place(columns, size, world, used):
	"""First free position, the lowest height first."""
	order = sorted(columns.items(), key=lambda c: -bin(c[1]).count("1"))
	for dz in range(used - size[2] + 1):
		for dy in range(used - size[1] + 1):
			for dx in range(used - size[0] + 1):
				if not any(world.get((x + dx, y + dy), 0) & (bits << dz) for (x, y), bits in order):
					return dx, dy, dz
	return None


def pack_shapes(maps, gap, shell_only):
	"""Let the maps interlock. The space between maps without a shell becomes solid."""
	shapes = {}
	for path, _, mins, maxs, boxes in maps:
		closed = shell_only is None or path.stem in shell_only
		shapes[path] = shape([([v - SHELL for v in mins], [v + SHELL for v in maxs])] if closed else boxes, gap / 2)
	world, offsets, count = {}, {}, 2 * WORLD_LIMIT // CELL
	for path in sorted(shapes, key=lambda p: -sum(bin(b).count("1") for b in shapes[p][0].values())):
		columns, lo, size = shapes[path]
		spot = place(columns, size, world, count)
		if not spot:
			raise SystemExit(f"{path.stem} does not fit into the world")
		for (x, y), bits in columns.items():
			key = x + spot[0], y + spot[1]
			world[key] = world.get(key, 0) | bits << spot[2]
		offsets[path] = [(spot[i] - lo[i]) * CELL - WORLD_LIMIT for i in range(3)]
	return offsets


def write_face(face, offset):
	points, texture, axes, tail, rest = face
	points = [points[i] + offset[i % 3] for i in range(9)]
	shift = [axes[4 * i + 3] - dot(axes[4 * i:4 * i + 3], offset) / (tail[1 + i] or 1.0) for i in (0, 1)]
	# the shift only counts modulo the texture size, keep the numbers small
	shift = [math.fmod(v, 65536) for v in shift]
	p = [num(v) for v in points]
	a = [num(v) for v in axes]
	return (f"( {p[0]} {p[1]} {p[2]} ) ( {p[3]} {p[4]} {p[5]} ) ( {p[6]} {p[7]} {p[8]} ) {texture} "
		f"[ {a[0]} {a[1]} {a[2]} {num(shift[0])} ] [ {a[4]} {a[5]} {a[6]} {num(shift[1])} ] "
		f"{num(tail[0])} {num(tail[1])} {num(tail[2])}{rest}\n")


def write_brush(brush, offset):
	return "{\n" + "".join(write_face(face, offset) for face in brush) + "}\n"


def box(mins, maxs, texture):
	x0, y0, z0 = mins
	x1, y1, z1 = maxs
	tx, ty, tz = "[ 1 0 0 0 ] [ 0 -1 0 0 ]", "[ 1 0 0 0 ] [ 0 0 -1 0 ]", "[ 0 1 0 0 ] [ 0 0 -1 0 ]"
	return ("{\n"
		f"( {x0} {y1} {z1} ) ( {x0} {y0} {z1} ) ( {x0} {y1} {z0} ) {texture} {tz} 0 1 1\n"
		f"( {x1} {y0} {z1} ) ( {x1} {y1} {z1} ) ( {x1} {y1} {z0} ) {texture} {tz} 0 1 1\n"
		f"( {x0} {y0} {z1} ) ( {x1} {y0} {z1} ) ( {x0} {y0} {z0} ) {texture} {ty} 0 1 1\n"
		f"( {x1} {y1} {z1} ) ( {x0} {y1} {z1} ) ( {x0} {y1} {z0} ) {texture} {ty} 0 1 1\n"
		f"( {x1} {y0} {z0} ) ( {x1} {y1} {z0} ) ( {x0} {y0} {z0} ) {texture} {tx} 0 1 1\n"
		f"( {x1} {y1} {z1} ) ( {x1} {y0} {z1} ) ( {x0} {y0} {z1} ) {texture} {tx} 0 1 1\n"
		"}\n")


def shell(mins, maxs, texture):
	lo, hi = [v - SHELL for v in mins], [v + SHELL for v in maxs]
	out = ""
	for axis in range(3):
		for low in (True, False):
			a, b = list(lo), list(hi)
			if low:
				b[axis] = mins[axis]
			else:
				a[axis] = maxs[axis]
			out += box(a, b, texture)
	return out


def dynamic_light(keys):
	"""env_dynlight with the colour, range and direction of a light or light_spot."""
	light = [float(v) for v in keys.get("_light", "255 255 255 200").split()]
	light += [200.0] * (4 - len(light)) if len(light) >= 3 else [255.0, 255.0, 255.0, 200.0][len(light):]
	out = {"classname": "env_dynlight", "origin": keys["origin"]}
	if "targetname" in keys:
		out["targetname"] = keys["targetname"]
	out["rendercolor"] = " ".join(num(max(0, min(255, v))) for v in light[:3])
	out["renderamt"] = num(max(256, min(1024, light[3] * 3)))
	out["brightness"] = "2"
	flags = int(keys.get("spawnflags", "0") or 0) & 1
	if keys["classname"] == "light_spot":
		angles = [float(v) for v in keys.get("angles", "0 0 0").split()] + [0.0] * 3
		yaw, pitch = angles[1], angles[0]
		angle = float(keys.get("angle", "0") or 0)
		if angle == -2:
			pitch = -90.0
		elif angle == -1:
			pitch = 90.0
		elif angle:
			yaw = angle
		if "pitch" in keys:
			pitch = float(keys["pitch"])
		cone = max(float(keys.get("_cone", "30") or 30), float(keys.get("_cone2", "0") or 0))
		out["angles"] = f"{num(-pitch)} {num(yaw)} 0"
		out["scale"] = num(min(150, 2 * cone))
	else:
		out["scale"] = "0"
		flags |= 2	# shadows of an omnidirectional light cost six passes
	out["spawnflags"] = str(flags)
	return list(out.items())


def main():
	parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
	parser.add_argument("maps", nargs="+", type=Path)
	parser.add_argument("-o", "--output", type=Path, required=True)
	parser.add_argument("--gap", type=int, default=128, help="space between two maps (default 128)")
	parser.add_argument("--shell-texture", default="BLACK", help="texture of the shells (default BLACK)")
	parser.add_argument("--shell-only", metavar="MAPS", help="comma separated names of the maps which leak: only these get a shell. "
		"The space around the other maps is then solid and their outside faces are removed (default: a shell around every map)")
	parser.add_argument("--wad", help="WAD list of the result (default: all WADs of the source maps)")
	parser.add_argument("--dynlights", type=int, default=0, metavar="N", help="turn up to N lights of each map into env_dynlight")
	parser.add_argument("--all-entities", action="store_true", help="keep monsters, triggers and logic, their names get a prefix per map")
	parser.add_argument("--static", action="store_true", help="turn doors, breakables and other opaque brush entities into world geometry, "
		"drop sprites and decals. For worlds with more entities than the game allows")
	parser.add_argument("--interactive", action="store_true", help="like --static, but keep doors, switches, "
		"their logic and switchable lights")
	args = parser.parse_args()
	args.static |= args.interactive
	if args.static and args.all_entities:
		parser.error("--static and --all-entities exclude each other")

	shell_only = None if args.shell_only is None else set(args.shell_only.split(","))

	with ProcessPoolExecutor() as pool:
		maps = list(pool.map(load, args.maps))
	offsets = pack(maps, args.gap) or pack_shapes(maps, args.gap, shell_only)

	world, entities, layout, wads, single = [], [], [], [], set()
	worldkeys = dict(maps[0][1][0][0])
	edicts = 1
	for path, source, mins, maxs, _ in maps:
		offset, prefix = offsets[path], path.stem + "_"
		names = {v for pairs, _ in source for k, v in pairs if k == "targetname"}
		for wad in dict(source[0][0]).get("wad", "").split(";"):
			wad = re.split(r"[\\/]", wad)[-1]
			if wad and wad.lower() not in wads:
				wads.append(wad.lower())
		world += [write_brush(brush, offset) for brush in source[0][1]]
		if shell_only is None or path.stem in shell_only:
			world.append(shell([mins[i] + offset[i] for i in range(3)], [maxs[i] + offset[i] for i in range(3)], args.shell_texture))

		lights = [i for i, (pairs, _) in enumerate(source) if dict(pairs).get("classname") in ("light", "light_spot") and "origin" in dict(pairs)]
		# switchable lights first, then spot lights, spread over the map
		ranked = sorted(lights, key=lambda i: ("targetname" not in dict(source[i][0]), dict(source[i][0])["classname"] != "light_spot"))
		first = ranked[:args.dynlights * 4]
		dynamic = set(first[::max(1, len(first) // max(1, args.dynlights))][:args.dynlights])

		view = None
		for index, (pairs, brushes) in enumerate(source[1:], 1):
			keys = dict(pairs)
			name = keys.get("classname", "")
			if name == "info_player_start" and "origin" in keys and view is None:
				view = [float(v) + offset[i] for i, v in enumerate(keys["origin"].split())]
			if name == "info_player_start" and name in single and "origin" in keys:
				# pxbsp fills every room which has no entity in it and is open to the outside
				pairs, keys, name = [("classname", "info_null"), ("origin", keys["origin"])], {"classname": "info_null"}, "info_null"
			if name in DROPPED or (name in SINGLE and name in single):
				continue
			if brushes:
				# pxcsg takes the origin from the ORIGIN brush, an old key would only be a stray point outside of the map
				pairs = [(k, v) for k, v in pairs if k != "origin"]
			if name == "info_texlights":
				continue	# valid for the whole map, the lists of several maps would replace each other
			kept = INTERACTIVE if args.interactive else set()
			if args.interactive and "targetname" in keys:
				kept = kept | INTERACTIVE_NAMED
			if not args.all_entities and name not in VISUAL | kept and name not in SINGLE and name != "info_null":
				continue
			if args.static and brushes and name not in kept:
				if name in SOLID and keys.get("rendermode", "0") in ("0", ""):
					pairs, keys, name = [("classname", "func_detail")], {"classname": "func_detail"}, "func_detail"
					brushes = [brush for brush in brushes if brush[0][1].upper() != "ORIGIN"]
				elif name in SOLID:
					name = "func_wall"
			if args.static and name not in STATIC | kept and name not in SINGLE and name != "info_null":
				continue
			if index in dynamic:
				pairs = dynamic_light(keys)
			elif args.interactive and name in ("light", "light_spot"):
				if "targetname" in keys:	# pxcsg numbers the styles of the merged map anew
					pairs = [(k, v) for k, v in pairs if not (k == "style" and v.isdigit() and int(v) >= 32)]
			elif not args.all_entities:
				if name in ("light", "light_spot"):
					if int(keys.get("spawnflags", "0") or 0) & 1:
						continue	# starts off and nothing switches it on
					pairs = [(k, v) for k, v in pairs if k not in ("targetname", "pattern") and not (k == "style" and v.isdigit() and int(v) >= 32)]
				elif name == "func_wall" and "targetname" not in keys and keys.get("rendermode", "0") in ("0", "") and "origin" not in keys:
					pairs = [("classname", "func_detail")]
			if name in SINGLE:
				single.add(name)
			name = dict(pairs)["classname"]
			edicts += name not in COMPILE_ONLY
			if name == "env_dynlight" and dict(pairs).get("scale", "0") != "0":
				edicts += 1	# second PVS point
			text = "{\n"
			for key, value in pairs:
				if key == "origin":
					value = " ".join(num(float(v) + offset[i]) for i, v in enumerate(value.split()[:3]))
				elif key not in LITERAL_KEYS:
					key, value = rename(key, value, names, prefix)
				text += f'"{key}" "{value}"\n'
			entities.append(text + "".join(write_brush(brush, offset) for brush in brushes) + "}\n")
		layout.append({"map": path.stem, "offset": offset, "mins": [mins[i] + offset[i] for i in range(3)],
			"maxs": [maxs[i] + offset[i] for i in range(3)], "view": view})

	head = {"classname": "worldspawn", "mapversion": "220", "_format": "pxwm", "wad": args.wad or ";".join(wads), "MaxRange": "65536"}
	if "skyname" in worldkeys:
		head["skyname"] = worldkeys["skyname"]
	with open(args.output, "w", encoding="latin-1", newline="\n") as out:
		out.write("{\n" + "".join(f'"{k}" "{v}"\n' for k, v in head.items()))
		out.writelines(world)
		out.write("}\n")
		out.writelines(entities)
	args.output.with_suffix(".json").write_text(json.dumps(layout, indent="\t") + "\n")
	print(f"{len(maps)} maps, {len(entities)} entities, about {edicts} edicts at runtime -> {args.output}")
	if edicts > 32000:
		print("warning: the game allows 32768 edicts at the same time", file=sys.stderr)


if __name__ == "__main__":
	main()
