#!/usr/bin/env python3
# Copyright (C) 2026 PrimeXT contributors
# SPDX-License-Identifier: GPL-3.0-or-later
"""Extract the textures of WAD3 files as PNG and prepare them for upscaling.

    python3 scripts/asset_tools/extract_wad.py -o work halflife.wad xeno.wad liquids.wad

work/original/    every texture in its original size, RGBA for "{" textures
work/upscale_in/  the same texture with a wrapped border, so an upscaler that
                  works on single images keeps the texture tileable
work/textures.json  name, size, border, type and material of every texture

Give upscale_in/ to the upscaler of your choice and write the results with the
same file names to work/upscale_out/. Then run

    python3 scripts/asset_tools/extract_wad.py -o work --finish

It cuts off the border and writes work/textures/<name>.tga together with first
versions of <name>_norm.tga and <name>_gloss.tga for the PBR renderer. They are
estimated from the brightness and the material, not measured: check them. The game
finds .tga and .dds files in textures/, convert_textures.py makes compressed .dds.

Only extract textures from games that you own and do not redistribute them.
"""

import argparse
import json
import struct
import sys
from pathlib import Path

try:
	from PIL import Image, ImageChops, ImageFilter
except ImportError:
	sys.exit("Pillow is required: python3 -m pip install Pillow")

BORDER = 16
TYPES = {"M": "metal", "V": "vent", "D": "dirt", "S": "slosh", "T": "tile", "G": "grate", "W": "wood", "P": "computer", "Y": "glass"}
# smoothness and metalness (0..255) of the generated _gloss texture
SURFACE = {"metal": (140, 255), "vent": (130, 255), "grate": (120, 255), "dirt": (30, 0), "slosh": (230, 0), "tile": (170, 0),
	"wood": (80, 0), "computer": (120, 0), "glass": (235, 0), "concrete": (50, 0)}


def read_wad(path):
	data = path.read_bytes()
	if data[:4] != b"WAD3":
		raise SystemExit(f"{path}: not a WAD3 file")
	count, table = struct.unpack_from("<ii", data, 4)
	for index in range(count):
		offset, disksize, size, kind, compression, name = struct.unpack_from("<iiibbxx16s", data, table + index * 32)
		if kind != 0x43 or compression:
			continue	# only miptex lumps
		name = name.split(b"\0")[0].decode("latin-1")
		width, height, mip0 = struct.unpack_from("<III", data, offset + 16)
		if not 0 < width <= 4096 or not 0 < height <= 4096 or not mip0:
			print(f"{path.name}: {name}: bad size, skipped", file=sys.stderr)
			continue
		pixels = data[offset + mip0:offset + mip0 + width * height]
		palette = offset + mip0 + width * height * 85 // 64 + 2
		palette = data[palette:palette + 768]
		if len(pixels) != width * height or len(palette) != 768:
			print(f"{path.name}: {name}: truncated, skipped", file=sys.stderr)
			continue
		image = Image.frombytes("P", (width, height), pixels)
		image.putpalette(palette)
		rgb = image.convert("RGB")
		if name.startswith("{"):
			mask = Image.frombytes("L", (width, height), bytes(0 if p == 255 else 255 for p in pixels))
			rgb = bleed(rgb, mask)
			rgb.putalpha(mask)
		yield name, rgb


def bleed(rgb, mask):
	"""Replace the blue key colour by the neighbour colours, otherwise the edges turn blue when scaled."""
	result, known = rgb.copy(), mask.copy()
	result.paste((0, 0, 0), mask=ImageChops.invert(mask))
	for _ in range(8):
		weight = known.filter(ImageFilter.BoxBlur(1))
		color = result.filter(ImageFilter.BoxBlur(1))
		pixels, weights = color.load(), weight.load()
		done, target = known.load(), result.load()
		grown = known.copy()
		mark = grown.load()
		for y in range(rgb.height):
			for x in range(rgb.width):
				if not done[x, y] and weights[x, y]:
					target[x, y] = tuple(min(255, c * 255 // weights[x, y]) for c in pixels[x, y])
					mark[x, y] = 255
		known = grown
	return result


def wrap(image, border):
	"""Surround the image with its own opposite edges."""
	width, height = image.size
	result = Image.new(image.mode, (width + 2 * border, height + 2 * border))
	for y in range(border % height - height, height + 2 * border, height):
		for x in range(border % width - width, width + 2 * border, width):
			result.paste(image, (x, y))
	return result


def file_name(name):
	return name.lower()		# the game finds textures regardless of case


def load_materials(path):
	materials = {}
	for line in path.read_text(encoding="latin-1").splitlines():
		words = line.split("//")[0].split()
		if len(words) == 2 and words[0].upper() in TYPES:
			materials[words[1].upper()] = TYPES[words[0].upper()]
	return materials


def material_of(name, materials):
	# materials.txt has the names without the animation and transparency prefix, 12 characters count
	plain = name.upper()
	if plain[:1] in "+-" and len(plain) > 2:
		plain = plain[2:]
	plain = plain.lstrip("{!~")
	return materials.get(plain[:12], "slosh" if name.startswith("!") else "concrete")


def extract(args):
	materials = {}
	for path in args.materials or []:
		materials.update(load_materials(path))
	materials = {k[:12]: v for k, v in materials.items()}
	original, prepared = args.output / "original", args.output / "upscale_in"
	original.mkdir(parents=True, exist_ok=True)
	prepared.mkdir(parents=True, exist_ok=True)
	table = {}
	for wad in args.wads:
		added = 0
		for name, image in read_wad(wad):
			key = file_name(name)
			if key in table:
				continue	# the first WAD wins
			if "/" in key or "\\" in key:
				print(f"{wad.name}: {name}: bad name, skipped", file=sys.stderr)
				continue
			image.save(original / f"{key}.png")
			decal = "decal" in wad.stem.lower() or "spray" in wad.stem.lower()
			border = 0 if decal else BORDER
			(wrap(image, border) if border else image).save(prepared / f"{key}.png")
			table[key] = {"wad": wad.name, "width": image.width, "height": image.height, "border": border,
				"alpha": image.mode == "RGBA", "decal": decal, "material": material_of(name, materials)}
			added += 1
		print(f"{wad.name}: {added} textures")
	(args.output / "textures.json").write_text(json.dumps(table, indent="\t", sort_keys=True) + "\n")
	print(f"{len(table)} textures -> {args.output}")


def normal_map(image, strength):
	"""DirectX style normal map (green points down) from the brightness, tileable."""
	height = image.convert("L").filter(ImageFilter.GaussianBlur(max(1, image.width / 512)))
	dx = ImageChops.subtract(ImageChops.offset(height, 1, 0), ImageChops.offset(height, -1, 0), 2 / strength, 128)
	dy = ImageChops.subtract(ImageChops.offset(height, 0, 1), ImageChops.offset(height, 0, -1), 2 / strength, 128)
	nx, ny = dx.tobytes(), dy.tobytes()
	nz = bytes(int(max(0.0, 16129 - (x - 128) ** 2 - (y - 128) ** 2) ** 0.5) + 128 for x, y in zip(nx, ny))
	return Image.merge("RGB", (dx, dy, Image.frombytes("L", image.size, nz)))


def gloss_map(image, material):
	"""R smoothness, G metalness, B ambient occlusion, A specular intensity."""
	smooth, metal = SURFACE[material]
	gray = image.convert("L")
	detail = ImageChops.subtract(gray, gray.filter(ImageFilter.GaussianBlur(image.width / 16)), 4, 128)
	smoothness = detail.point([max(0, min(255, smooth + v - 128)) for v in range(256)])
	occlusion = detail.point([max(0, min(255, 255 + 2 * min(0, v - 128))) for v in range(256)])
	size = image.size
	return Image.merge("RGBA", (smoothness, Image.new("L", size, metal), occlusion, Image.new("L", size, 255)))


def finish_one(job):
	key, info, source, output, strength, ext = job
	image = Image.open(source)
	image = image.convert("RGBA" if info["alpha"] else "RGB")
	border = info["border"]
	scale = image.width / (info["width"] + 2 * border)
	if scale < 1 or abs(image.height - (info["height"] + 2 * border) * scale) > 1:
		return f"{key}: {image.width}x{image.height} does not match the prepared texture, skipped"
	cut = round(border * scale)
	image = image.crop((cut, cut, cut + round(info["width"] * scale), cut + round(info["height"] * scale)))
	image.save(output / f"{key}.{ext}")
	if not info["decal"] and not key.startswith("!"):
		normal_map(image.convert("RGB"), strength).save(output / f"{key}_norm.{ext}")
		gloss_map(image.convert("RGB"), info["material"]).save(output / f"{key}_gloss.{ext}")
	return None


def finish(args):
	from concurrent.futures import ProcessPoolExecutor
	table = json.loads((args.output / "textures.json").read_text())
	source, output = args.output / "upscale_out", args.output / "textures"
	output.mkdir(exist_ok=True)
	jobs = [(key, info, source / f"{key}.png", output, args.normal_strength, args.format) for key, info in table.items() if (source / f"{key}.png").exists()]
	if not jobs:
		raise SystemExit(f"no upscaled textures in {source}")
	with ProcessPoolExecutor() as pool:
		problems = [p for p in pool.map(finish_one, jobs, chunksize=8) if p]
	print("\n".join(problems + [f"{len(jobs) - len(problems)} of {len(table)} textures -> {output}"]))


def main():
	parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
	parser.add_argument("wads", nargs="*", type=Path)
	parser.add_argument("-o", "--output", type=Path, required=True, help="work directory")
	parser.add_argument("--materials", type=Path, action="append", help="sound/materials.txt of the game")
	parser.add_argument("--format", choices=("tga", "png"), default="tga", help="file type written by --finish, the game does not look for .png (default tga)")
	parser.add_argument("--finish", action="store_true", help="turn upscale_out/ into textures with normal and gloss maps")
	parser.add_argument("--normal-strength", type=float, default=2.0)
	args = parser.parse_args()
	if args.finish:
		finish(args)
	elif args.wads:
		extract(args)
	else:
		parser.error("no WAD files given")


if __name__ == "__main__":
	main()
