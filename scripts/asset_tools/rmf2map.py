#!/usr/bin/env python3
# Copyright (C) 2026 PrimeXT contributors
# SPDX-License-Identifier: GPL-3.0-or-later
"""Convert a Worldcraft/Hammer 3.x RMF file (version 1.8 or 2.2) to a Valve 220 .map.

    python3 scripts/asset_tools/rmf2map.py c1a0.rmf c1a0.map
"""

import math
import struct
import sys
from pathlib import Path


class Reader:
	def __init__(self, data):
		self.data, self.pos = data, 0

	def raw(self, size):
		if self.pos + size > len(self.data):
			raise ValueError(f"unexpected end of file at offset {self.pos}")
		self.pos += size
		return self.data[self.pos - size:self.pos]

	def unpack(self, fmt):
		return struct.unpack("<" + fmt, self.raw(struct.calcsize("<" + fmt)))

	def int(self):
		return self.unpack("i")[0]

	def nstring(self):
		return cstring(self.raw(self.raw(1)[0]))


def cstring(raw):
	return raw.split(b"\0")[0].decode("latin-1")


def num(value):
	return f"{value:.6g}" if abs(value - round(value)) > 1e-6 else str(int(round(value)))


def quake_axes(p, angle):
	"""Texture axes of the old map format: dominant plane axis, then rotation."""
	a = [p[i] - p[i + 3] for i in range(3)]
	b = [p[i + 6] - p[i + 3] for i in range(3)]
	n = (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
	# z wins ties over x, x over y, like the compilers do
	axis = max((2, 0, 1), key=lambda i: round(abs(n[i]) / max(map(abs, n)), 6))
	si, ti = {2: (0, 1), 0: (1, 2), 1: (0, 2)}[axis]
	sin, cos = math.sin(math.radians(angle)), math.cos(math.radians(angle))
	u, v = [0.0] * 3, [0.0] * 3
	u[si], u[ti] = cos, sin
	v[si], v[ti] = sin, -cos
	return u, v


class Rmf:
	def __init__(self, data):
		self.r = Reader(data)
		self.version = round(self.r.unpack("f")[0], 1)
		if self.r.raw(3) != b"RMF" or self.version not in (1.8, 2.2):
			raise ValueError(f"not a supported RMF file (version {self.version})")
		for _ in range(self.r.int()):  # visgroups
			self.r.raw(128 + 4 + 4 + 1 + 3)  # name, colour, id, visible, padding
		self.world_solids, self.entities = [], []
		if self.r.nstring() != "CMapWorld":
			raise ValueError("CMapWorld expected")
		self.children(self.world_solids)
		self.world_keys = self.entity_data()

	def children(self, solids):
		self.r.raw(4 + 3)  # visgroup, colour
		for _ in range(self.r.int()):
			kind = self.r.nstring()
			if kind == "CMapSolid":
				self.solid(solids)
			elif kind == "CMapGroup":
				self.children(solids)
			elif kind == "CMapEntity":
				own = []
				self.children(own)
				keys = self.entity_data()
				self.r.raw(2)
				origin = self.r.unpack("3f")
				self.r.raw(4)
				if not own:
					keys = [(k, v) for k, v in keys if k != "origin"]
					keys.append(("origin", " ".join(num(c) for c in origin)))
				self.entities.append((keys, own))
			else:
				raise ValueError(f"unknown object {kind!r} at offset {self.r.pos}")

	def solid(self, solids):
		self.children(solids)
		faces = []
		for _ in range(self.r.int()):
			texture = cstring(self.r.raw(260))
			if self.version > 2:
				ux, uy, uz, us, vx, vy, vz, vs, angle, sx, sy = self.r.unpack("11f")
			else:
				angle, us, vs, sx, sy = self.r.unpack("5f")
			self.r.raw(16)
			self.r.raw(12 * self.r.int())  # vertices, the plane points are enough
			p = self.r.unpack("9f")
			if self.version < 2:
				(ux, uy, uz), (vx, vy, vz) = quake_axes(p, angle)
			points = " ".join(f"( {num(p[i])} {num(p[i + 1])} {num(p[i + 2])} )" for i in (0, 3, 6))
			faces.append(f"{points} {texture} [ {num(ux)} {num(uy)} {num(uz)} {num(us)} ] "
				f"[ {num(vx)} {num(vy)} {num(vz)} {num(vs)} ] {num(angle)} {num(sx)} {num(sy)} ")
		if faces:
			solids.append(faces)

	def entity_data(self):
		classname = self.r.nstring()
		self.r.raw(4)
		flags = self.r.int()
		keys = [("classname", classname)]
		if flags:
			keys.append(("spawnflags", str(flags)))
		for _ in range(self.r.int()):
			key, value = self.r.nstring(), self.r.nstring()
			if key not in ("classname", "spawnflags"):
				keys.append((key, value))
		self.r.raw(12)
		return keys

	def write(self, path):
		with open(path, "w", encoding="latin-1", newline="\n") as out:
			for keys, solids in [(self.world_keys + [("mapversion", "220")], self.world_solids), *self.entities]:
				out.write("{\n")
				for key, value in dict(keys).items():
					out.write(f'"{key}" "{value}"\n')
				for faces in solids:
					out.write("{\n" + "\n".join(faces) + "\n}\n")
				out.write("}\n")


def main():
	if len(sys.argv) != 3:
		sys.exit(__doc__)
	rmf = Rmf(Path(sys.argv[1]).read_bytes())
	rmf.write(sys.argv[2])
	print(f"{sys.argv[2]}: {len(rmf.world_solids)} world solids, {len(rmf.entities)} entities")


if __name__ == "__main__":
	main()
