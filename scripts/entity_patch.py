#!/usr/bin/env python3
# Copyright (C) 2026 PrimeXT contributors
# SPDX-License-Identifier: GPL-3.0-or-later
"""Writes maps/<name>.ent: the entities of a BSP30 map plus those of another file.

The engine reads the .ent file instead of the entities in the map if it is not
older than the map. Used to extend maps that are not ours and stay unchanged.

usage: entity_patch.py <map.bsp> <additions.ent> <out.ent>
"""
import struct
import sys


def main():
	if len(sys.argv) != 4:
		sys.exit(__doc__)
	bsp, additions, out = sys.argv[1:]

	with open(bsp, "rb") as f:
		data = f.read()
	if len(data) < 12 or struct.unpack_from("<i", data)[0] != 30:
		sys.exit(f"{bsp}: not a BSP30 map")
	offset, length = struct.unpack_from("<ii", data, 4)
	if offset < 0 or length < 0 or offset + length > len(data):
		sys.exit(f"{bsp}: broken entity lump")
	entities = data[offset:offset + length].split(b"\0")[0]

	with open(additions, "rb") as f:
		extra = b"".join(line for line in f if not line.lstrip().startswith(b"//"))

	with open(out, "wb") as f:
		f.write(entities.rstrip() + b"\n" + extra)


if __name__ == "__main__":
	main()
