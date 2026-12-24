#!/usr/bin/env python3
# Copyright (C) 2026 PrimeXT contributors
# SPDX-License-Identifier: GPL-3.0-or-later
"""Join maps at their level changes to continuous .map files.

    python3 scripts/asset_tools/join_maps.py --bsp compiled/ -o joined/ c1a0.map c1a0d.map ...

trigger_changelevel names the next map and an info_landmark, which marks the same
place in both maps. The maps are moved until their landmarks match. Both maps have
a copy of the passage and close it behind the trigger, so everything of a map that
stands in the open space of its neighbour is cut away.

The open space comes from the compiled BSP30 files (<bsp>/<map>.bsp, without leaks,
pxcsg + pxbsp are enough). Maps that would occupy the same space as another map
which is not their neighbour start a new group. Every group becomes one .map file,
merge_maps.py can place the groups side by side.

info_texlights entities apply to the whole map, those of different maps would replace
each other. They are left out, pxrad takes the lamps from a .rad file instead. Level
changes are left out as well, the original next map does not know the joined map.
"""

import argparse
import collections
import math
import struct
import sys
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from merge_maps import dot, cross, grow_bounds, num, parse, rename, write_face

SOLID_CONTENTS = (-2, -6)	# solid and sky
THICKNESS = 0.25		# thinner overlaps are the same wall in both maps
SAMPLE = 48			# smallest grid of the overlap test
MAX_GRID = 200000		# points of this grid per map, larger maps get a coarser grid
BUCKET = 256			# grid to find the cells near a brush
# ordinary keys, everything else in a multi_manager is the name of a target
KEYWORDS = {"classname", "targetname", "target", "origin", "angles", "angle", "wait", "delay", "speed", "health", "style", "spawnflags",
	"model", "message", "master", "sounds", "volume", "scale", "damage", "height", "width", "map", "pattern", "count", "mode"}
NULL_AXES = [1.0, 0.0, 0.0, 0.0, 0.0, -1.0, 0.0, 0.0]


class Tree:
	"""Hull 0 of the world of a BSP30 file."""

	def __init__(self, path):
		data = path.read_bytes()
		if struct.unpack_from("<i", data)[0] != 30:
			raise SystemExit(f"{path}: not a BSP30 file")

		def lump(index, form):
			offset, size = struct.unpack_from("<ii", data, 4 + 8 * index)
			return list(struct.iter_unpack("<" + form, data[offset:offset + size]))

		planes = lump(1, "4fi")
		self.leafs = [leaf[0] for leaf in lump(10, "ii6h2H4B")]
		self.nodes = [(planes[n[0]], n[1], n[2]) for n in lump(5, "i2h6h2H")]
		model = lump(14, "9f4i3i")[0]
		self.head, self.mins, self.maxs = model[9], model[0:3], model[3:6]

	def is_open(self, x, y, z):
		node = self.head
		while node >= 0:
			(a, b, c, dist, kind), front, back = self.nodes[node]
			value = x if kind == 0 else y if kind == 1 else z if kind == 2 else a * x + b * y + c * z
			node = front if value >= dist else back
		return self.leafs[-1 - node] not in SOLID_CONTENTS

	def samples(self):
		"""Return points in the open space and the size of this space."""
		volume = math.prod(self.maxs[i] - self.mins[i] for i in range(3))
		step = max(SAMPLE, math.ceil((volume / MAX_GRID) ** (1 / 3)))
		axes = [range(int(self.mins[i]) + step // 2, int(self.maxs[i]), step) for i in range(3)]
		points = [(x, y, z) for x in axes[0] for y in axes[1] for z in axes[2] if self.is_open(x, y, z)]
		return points, len(points) * step ** 3

	def open_cells(self, mins, maxs):
		"""Convex open leafs that touch the box."""
		cells = []
		stack = [(self.head, box_poly(mins, maxs))]
		while stack:
			node, poly = stack.pop()
			if node < 0:
				if self.leafs[-1 - node] not in SOLID_CONTENTS:
					cells.append(poly)
				continue
			(a, b, c, dist, _), front, back = self.nodes[node]
			outer, inner = split(poly, (a, b, c), dist)
			if outer:
				stack.append((front, outer))
			if inner:
				stack.append((back, inner))
		return cells


# A polyhedron is a list of (normal, dist, winding, face), the normals point out of it,
# face is the face of the .map file or None for a cut
def base_winding(normal, dist):
	axis = max(range(3), key=lambda i: abs(normal[i]))
	side = cross((1, 0, 0) if axis == 2 else (0, 0, 1), normal)
	length = math.sqrt(dot(side, side))
	side = [v / length * 65536 for v in side]
	up = cross(normal, side)
	return [[normal[i] * dist + s * side[i] + t * up[i] for i in range(3)] for s, t in ((-1, -1), (1, -1), (1, 1), (-1, 1))]


def clip(winding, normal, dist, epsilon=0.01):
	"""The part of the winding behind the plane."""
	dists = [dot(point, normal) - dist for point in winding]
	if max(dists) <= epsilon:
		return winding
	if min(dists) >= -epsilon:
		return []
	out = []
	for i, point in enumerate(winding):
		j = (i + 1) % len(winding)
		if dists[i] <= epsilon:
			out.append(point)
		if (dists[i] > epsilon and dists[j] < -epsilon) or (dists[i] < -epsilon and dists[j] > epsilon):
			f = dists[i] / (dists[i] - dists[j])
			out.append([point[k] + f * (winding[j][k] - point[k]) for k in range(3)])
	return out if len(out) >= 3 else []


def make_poly(planes):
	poly = []
	for index, (normal, dist, face) in enumerate(planes):
		winding = base_winding(normal, dist)
		for other, (n, d, _) in enumerate(planes):
			if other != index and winding:
				winding = clip(winding, n, d)
		if winding:
			poly.append((normal, dist, winding, face))
	return poly if len(poly) >= 4 else None


def box_poly(mins, maxs):
	planes = []
	for i in range(3):
		normal = tuple(float(i == k) for k in range(3))
		planes += [(normal, maxs[i], None), (tuple(-v for v in normal), -mins[i], None)]
	return make_poly(planes)


def brush_poly(brush):
	planes = []
	for face in brush:
		a, b, c = face[0][0:3], face[0][3:6], face[0][6:9]
		normal = cross([a[i] - b[i] for i in range(3)], [c[i] - b[i] for i in range(3)])
		length = math.sqrt(dot(normal, normal))
		if length:
			normal = tuple(v / length for v in normal)
			planes.append((normal, dot(normal, b), face))
	return make_poly(planes)


def split(poly, normal, dist):
	"""Return the parts in front of and behind the plane, None for a missing part."""
	dists = [dot(point, normal) - dist for side in poly for point in side[2]]
	if max(dists) <= THICKNESS:
		return None, poly
	if min(dists) >= -THICKNESS:
		return poly, None
	planes = [side[:2] + (side[3],) for side in poly]
	back = make_poly(planes + [(tuple(normal), dist, None)])
	front = make_poly(planes + [(tuple(-v for v in normal), -dist, None)])
	return front, back


def bounds(poly):
	points = [point for side in poly for point in side[2]]
	return [min(p[i] for p in points) for i in range(3)], [max(p[i] for p in points) for i in range(3)]


def inside(a, b):
	return all(a[0][i] > b[0][i] - 1 and a[1][i] < b[1][i] + 1 for i in range(3))


def touches(a, b):
	return all(a[0][i] < b[1][i] - THICKNESS and b[0][i] < a[1][i] - THICKNESS for i in range(3))


def separated(poly, cell):
	for sides, other in ((poly, cell), (cell, poly)):
		points = [point for side in other for point in side[2]]
		for normal, dist, _, _ in sides:
			if all(dot(point, normal) - dist > -THICKNESS for point in points):
				return True
	return False


def is_closed(poly, box):
	"""A splinter thinner than the clipping tolerance can lose a side, its other sides would then be endless."""
	again = make_poly([side[:2] + (side[3],) for side in poly])
	return again is not None and inside(bounds(again), box)


def subtract(poly, cells):
	"""Cut the convex cells out of the polyhedron. Returns the remaining pieces."""
	pieces, cut = [(poly, bounds(poly))], False
	for cell, box in cells:
		result = []
		for piece, piece_box in pieces:
			if not touches(piece_box, box) or separated(piece, cell):
				result.append((piece, piece_box))
				continue
			cut, rest = True, piece
			for normal, dist, _, _ in cell:
				front, rest = split(rest, normal, dist)
				if front:
					result.append((front, bounds(front)))
				if not rest:
					break
		pieces = result
	return [piece for piece, box in pieces if is_closed(piece, box)] if cut else None


def cut_face(normal, dist, winding):
	center = [sum(p[i] for p in winding) / len(winding) for i in range(3)]
	offset = dist - dot(center, normal)
	center = [center[i] + normal[i] * offset for i in range(3)]
	axis = max(range(3), key=lambda i: abs(normal[i]))
	side = cross((1, 0, 0) if axis == 2 else (0, 0, 1), normal)
	length = math.sqrt(dot(side, side))
	side = [v / length for v in side]
	up = cross(normal, side)
	# cross(first - second, third - second) is the normal
	points = [center[i] + 64 * side[i] for i in range(3)] + center + [center[i] + 64 * up[i] for i in range(3)]
	return points, "NULL", NULL_AXES, [0.0, 1.0, 1.0], ""


def buckets(box):
	axes = [range(int(box[0][i] // BUCKET), int(box[1][i] // BUCKET) + 1) for i in range(3)]
	return [(x, y, z) for x in axes[0] for y in axes[1] for z in axes[2]]


def is_solid(brush):
	names = [face[1].upper() for face in brush]
	return not any(name[0] in "!*" or name in ("ORIGIN", "AAATRIGGER", "HINT", "SKIP", "CLIP") for name in names)


def cut_map(job):
	"""Cut the world of one map at the open space of its neighbours."""
	name, path, others = job
	world = parse(path)[0][1]
	cells, index = [], collections.defaultdict(list)
	for bsp, offset in others:
		tree = Tree(bsp)
		for cell in tree.open_cells([v - 1 for v in tree.mins], [v + 1 for v in tree.maxs]):
			moved = [(n, d + dot(n, offset), [[p[i] + offset[i] for i in range(3)] for p in w], f) for n, d, w, f in cell]
			cells.append((moved, bounds(moved)))
	for number, (_, box) in enumerate(cells):
		for key in buckets(box):
			index[key].append(number)
	out, changed, removed = [], 0, 0
	for brush in world:
		poly = brush_poly(brush) if is_solid(brush) else None
		near = []
		if poly:
			box = bounds(poly)
			near = [cells[i] for i in sorted({i for key in buckets(box) for i in index.get(key, ())}) if touches(box, cells[i][1])]
		pieces = subtract(poly, near) if near else None
		if pieces is None:
			out.append(brush)
			continue
		changed += 1
		removed += not pieces
		out += [[side[3] or cut_face(*side[:3]) for side in piece] for piece in pieces]
	return name, out, len(world), changed, removed


def read_map(path):
	entities = parse(path)
	marks, triggers = {}, []
	for pairs, _ in entities:
		keys = {k.lower(): v for k, v in pairs}
		if keys.get("classname") == "info_landmark" and "targetname" in keys:
			marks[keys["targetname"].lower()] = [float(v) for v in keys["origin"].split()]
		elif keys.get("classname") == "trigger_changelevel":
			triggers.append((keys.get("map", "").lower().strip("/ "), keys.get("landmark", "").lower()))
	return path.stem.lower(), path, marks, triggers


def sample_map(job):
	return job[0], Tree(job[1]).samples()


def count_shared(job):
	"""Number of open samples of the first map that are open in the second one, too."""
	tree, points, offset = Tree(job[0]), job[1], job[2]
	step = max(1, len(points) // 3000)
	return step * sum(tree.is_open(*(p[i] - offset[i] for i in range(3))) for p in points[::step])


def find_groups(maps, bsps, pool, limit, same):
	links = collections.defaultdict(dict)
	for name, (_, marks, triggers) in maps.items():
		for target, mark in triggers:
			if target == name or target not in maps or mark not in marks or mark not in maps[target][1]:
				continue
			offset = tuple(marks[mark][i] - maps[target][1][mark][i] for i in range(3))
			links[name][target, offset] = True
			links[target][name, tuple(-v for v in offset)] = True
	samples = dict(pool.map(sample_map, bsps.items()))
	trees = {name: Tree(path) for name, path in bsps.items()}
	placed, groups = set(), []
	for start in maps:
		if start in placed:
			continue
		offsets, queue = {start: (0.0, 0.0, 0.0)}, [start]
		for name in queue:
			for target, link in links[name]:
				if target in offsets or target in placed:
					continue
				offset = tuple(offsets[name][i] + link[i] for i in range(3))
				jobs, limits = [], []
				for other in offsets:
					delta = tuple(offset[i] - offsets[other][i] for i in range(3))
					a, b = trees[other], trees[target]
					if not all(a.mins[i] < b.maxs[i] + delta[i] and b.mins[i] + delta[i] < a.maxs[i] for i in range(3)):
						continue
					small, big = sorted((other, target), key=lambda m: samples[m][1])
					jobs.append((bsps[big], samples[small][0], delta if big == target else tuple(-v for v in delta)))
					neighbour = any(m == other for m, _ in links[target])
					limits.append((other, (same if neighbour else limit) * len(samples[small][0])))
				clash = [other for (other, most), count in zip(limits, pool.map(count_shared, jobs)) if count > most]
				if clash:
					print(f"{target} starts a new group, it occupies the space of {', '.join(clash)}")
					continue
				offsets[target] = offset
				queue.append(target)
		placed.update(offsets)
		groups.append(offsets)
	return groups


def move_entity(pairs, brushes, offset, prefix, names):
	out = []
	for key, value in pairs:
		if key == "origin":
			value = " ".join(num(float(v) + offset[i]) for i, v in enumerate(value.split()[:3]))
		elif key not in ("classname", "model", "message", "map"):
			key, value = rename(key, value, names, prefix)
		out.append((key, value))
	return out, "".join("{\n" + "".join(write_face(face, offset) for face in brush) + "}\n" for brush in brushes)


def adopt(key, value, names, owners):
	"""Add the prefix to a reference to an entity of exactly one other map."""
	base = key.split("#")[0]
	if base not in names and len(owners.get(base, ())) == 1 and key not in KEYWORDS:
		key = owners[base][0] + "_" + key
	if key.lower() in ("target", "killtarget", "triggertarget", "master") and value not in names and len(owners.get(value, ())) == 1:
		value = owners[value][0] + "_" + value
	return key, value


def relink(key, value, prefix, twins):
	"""Replace references to an entity which was left out by the name of its copy."""
	if key == "targetname":
		return key, value
	base, mark, number = key.partition("#")
	if base.startswith(prefix) and base[len(prefix):] in twins:
		key = twins[base[len(prefix):]] + mark + number
	if value.startswith(prefix) and value[len(prefix):] in twins:
		value = twins[value[len(prefix):]]
	return key, value


def place_of(pairs, brushes, offset):
	"""Class and position, to find entities which exist in both maps."""
	keys = dict(pairs)
	if brushes:
		mins, maxs = [1e9] * 3, [-1e9] * 3
		for brush in brushes:
			grow_bounds(brush, mins, maxs)
		spot = [v + offset[i % 3] for i, v in enumerate(mins + maxs)]
	elif "origin" in keys:
		spot = [float(v) + offset[i] for i, v in enumerate(keys["origin"].split()[:3])]
	else:
		return None
	return keys.get("classname"), tuple(round(v / 4) for v in spot)


def main():
	parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
	parser.add_argument("maps", nargs="+", type=Path)
	parser.add_argument("--bsp", type=Path, required=True, help="folder with the compiled BSP30 file of every map")
	parser.add_argument("-o", "--output", type=Path, required=True, help="folder for the joined maps")
	parser.add_argument("--limit", type=float, default=0.02, help="open space two maps may share without a level change between them (default 0.02)")
	parser.add_argument("--same", type=float, default=0.6, help="open space two neighbours may share (default 0.6)")
	parser.add_argument("--jobs", type=int, default=8)
	args = parser.parse_args()

	with ProcessPoolExecutor(args.jobs) as pool:
		maps = {name: (path, marks, triggers) for name, path, marks, triggers in pool.map(read_map, args.maps)}
		bsps = {name: args.bsp / (name + ".bsp") for name in maps}
		for name in [name for name in maps if not bsps[name].exists()]:
			print(f"{name} skipped, there is no {bsps[name]}")
			del maps[name], bsps[name]
		groups = find_groups(maps, bsps, pool, args.limit, args.same)
		jobs = []
		for group in groups:
			for name in group:
				jobs.append((name, maps[name][0], [(bsps[other], tuple(group[other][i] - group[name][i] for i in range(3)))
					for other in group if other != name]))
		worlds = {}
		for name, brushes, before, changed, removed in pool.map(cut_map, jobs):
			worlds[name] = brushes
			if changed:
				print(f"{name}: {changed} of {before} brushes cut, {removed} removed, {len(brushes)} brushes left")

	args.output.mkdir(parents=True, exist_ok=True)
	for group in groups:
		# place -> name of the entity that is kept
		seen, entities, start = {}, [], next(iter(group))
		path = args.output / (start + (f"_{len(group)}" if len(group) > 1 else "") + ".map")
		with open(path, "w", encoding="latin-1", newline="\n") as out:
			source = {name: parse(maps[name][0]) for name in group}
			out.write("{\n" + "".join(f'"{k}" "{v}"\n' for k, v in source[start][0][0]))
			owners = collections.defaultdict(list)
			for name in group:
				for target in {v for pairs, _ in source[name] for k, v in pairs if k == "targetname"}:
					owners[target].append(name)
			for name, offset in group.items():
				for brush in worlds[name]:
					out.write("{\n" + "".join(write_face(face, offset) for face in brush) + "}\n")
				names = {v for pairs, _ in source[name] for k, v in pairs if k == "targetname"}
				own, kept, twins = {}, [], {}
				for pairs, brushes in source[name][1:]:
					if dict(pairs).get("classname") in ("info_texlights", "trigger_changelevel") and len(group) > 1:
						continue
					place, target = place_of(pairs, brushes, offset), dict(pairs).get("targetname")
					if place in seen:
						if target and seen[place]:
							twins[target] = seen[place]
						continue
					own[place] = target and name + "_" + target
					kept.append((pairs, brushes, target))
				# the logic of this map has to find the copy in the neighbour map
				present = {target for _, _, target in kept}
				twins = {old: new for old, new in twins.items() if old not in present}
				for pairs, brushes, _ in kept:
					keys, text = move_entity(pairs, brushes, offset, name + "_", names)
					# a name which only another map of the group has: the original game carries
					# the entity over at the level change
					keys = [adopt(key, value, names, owners) for key, value in keys]
					if twins:
						keys = [relink(key, value, name + "_", twins) for key, value in keys]
					entities.append("{\n" + "".join(f'"{k}" "{v}"\n' for k, v in keys) + text + "}\n")
				own.pop(None, None)
				seen.update(own)
			out.write("}\n")
			out.writelines(entities)
		print(f"{path}: {', '.join(group)}")


if __name__ == "__main__":
	main()
