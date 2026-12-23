#!/usr/bin/env python3
"""Convert source textures to engine-compatible DDS files.

Requires Python 3.9+ and Pillow with compressed DDS writing support (tested
with Pillow 13.0). Supported output formats are DXT1 (BC1), DXT3 (BC2), DXT5
(BC3) and BC5 (AT2/ATI2) with optional full mip chains. BC7 and BC6H are not
encoded by Pillow; use NVIDIA Texture Tools Exporter (texconv), Paint.NET or
the Photoshop DDS plugin for those formats.
"""

from __future__ import annotations

import argparse
import io
import os
import struct
import sys
import tempfile
from pathlib import Path
from typing import NoReturn

SOURCE_EXTS = {".png", ".tga", ".bmp", ".jpg", ".jpeg", ".webp", ".tif", ".tiff"}
DDS_FLAGS_MIPMAPCOUNT = 0x20000
DDS_CAPS_COMPLEX = 0x8
DDS_CAPS_MIPMAP = 0x400000
DDS_CAPS_TEXTURE = 0x1000
DDS_MAX_MIPS = 16  # xash3d/engine/common/imagelib/img_dds.h: DDS_MAX_MIPS
MAX_IMAGE_SIZE = 8192  # IMAGE_MAXWIDTH / IMAGE_MAXHEIGHT

PIL_FORMATS = {
    "dxt1": "DXT1",
    "dxt3": "DXT3",
    "dxt5": "DXT5",
    "bc5": "BC5",
}


def die(message: str, code: int = 2) -> NoReturn:
    print(f"error: {message}", file=sys.stderr)
    raise SystemExit(code)


def import_pillow():
    try:
        from PIL import Image
    except ImportError:
        die("Pillow is required: python3 -m pip install pillow")
    return Image


def pillow_has_compressed_dds(Image) -> bool:
    """Probe whether this Pillow build can write compressed DDS files."""
    try:
        buf = io.BytesIO()
        Image.new("RGBA", (8, 8), (1, 2, 3, 4)).save(
            buf, format="DDS", pixel_format="DXT5"
        )
        return buf.getvalue()[84:88] == b"DXT5"
    except Exception:
        return False


def has_transparency(img) -> bool:
    if "A" not in img.getbands():
        return False
    alpha = img.getchannel("A")
    low, _high = alpha.getextrema()
    return low < 255


def choose_format(requested: str, src: Path, transparent: bool) -> str:
    if requested != "auto":
        return requested
    stem = src.stem.lower()
    if stem.endswith("_norm") or stem.endswith("_hmap"):
        return "bc5"
    if transparent:
        return "dxt5"
    return "dxt1"


def prepare_image(Image, img, fmt: str, flip_green: bool, max_size: int, src: Path):
    """Normalize image mode, optionally resize and apply normal-map flip."""
    if "A" in img.getbands():
        has_alpha = has_transparency(img)
    else:
        has_alpha = False

    if max_size and (img.width > max_size or img.height > max_size):
        print(f"[resize] {src}: {img.width}x{img.height} -> max {max_size}px")
        img = img.copy()
        img.thumbnail((max_size, max_size), Image.Resampling.LANCZOS)

    if flip_green:
        if img.mode == "RGBA":
            r, g, b, a = img.split()
            g = g.point(lambda value: 255 - value)
            img = Image.merge("RGBA", (r, g, b, a))
        elif img.mode == "RGB":
            r, g, b = img.split()
            g = g.point(lambda value: 255 - value)
            img = Image.merge("RGB", (r, g, b))
        else:
            print(f"[warn] {src}: --flip-green ignored for mode {img.mode}")

    if fmt == "bc5":
        if has_alpha:
            print(f"[warn] {src}: BC5 stores only R/G; alpha channel discarded")
        return img.convert("RGB")
    if fmt == "dxt1":
        if has_alpha:
            print(f"[warn] {src}: DXT1 has no usable alpha; use dxt5/bc7 instead")
        return img.convert("RGB")
    return img.convert("RGBA")


def build_mip_chain(Image, img, no_mips: bool):
    levels = [img]
    if no_mips:
        return levels
    w, h = img.size
    while (w > 1 or h > 1) and len(levels) < DDS_MAX_MIPS:
        w = max(1, w // 2)
        h = max(1, h // 2)
        levels.append(img.resize((w, h), Image.Resampling.LANCZOS))
    return levels


def encode_dds(levels, fmt: str) -> bytes:
    """Encode pre-sized levels with Pillow's BCn codec and assemble DDS."""
    pil_format = PIL_FORMATS[fmt]
    headers = []
    payloads = []

    for level in levels:
        buf = io.BytesIO()
        level.save(buf, format="DDS", pixel_format=pil_format)
        data = buf.getvalue()
        if data[:4] != b"DDS ":
            raise RuntimeError("Pillow produced an invalid DDS header")
        fourcc = data[84:88]
        header_size = 128 + (20 if fourcc == b"DX10" else 0)
        headers.append(bytearray(data[:header_size]))
        payloads.append(data[header_size:])

    header = headers[0]
    top_w, top_h = levels[0].size
    mip_count = len(levels)

    flags = struct.unpack_from("<I", header, 8)[0]
    flags |= DDS_FLAGS_MIPMAPCOUNT
    struct.pack_into("<I", header, 8, flags)
    struct.pack_into("<II", header, 12, top_h, top_w)
    struct.pack_into("<I", header, 20, len(payloads[0]))
    struct.pack_into("<I", header, 24, 0)  # no volume depth
    struct.pack_into("<I", header, 28, mip_count)

    caps = struct.unpack_from("<I", header, 108)[0]
    caps |= DDS_CAPS_TEXTURE
    if mip_count > 1:
        caps |= DDS_CAPS_COMPLEX | DDS_CAPS_MIPMAP
    struct.pack_into("<I", header, 108, caps)

    out = bytearray(header)
    for payload in payloads:
        out.extend(payload)
    return bytes(out)


def collect_inputs(inputs, recursive: bool):
    tasks = []
    for raw in inputs:
        path = Path(raw)
        if path.is_dir():
            iterator = path.rglob("*") if recursive else path.glob("*")
            for item in sorted(iterator):
                if item.is_file() and item.suffix.lower() in SOURCE_EXTS:
                    tasks.append((item, item.relative_to(path)))
        elif path.is_file():
            if path.suffix.lower() not in SOURCE_EXTS:
                print(f"[error] {path}: unsupported source extension (expected image file)", file=sys.stderr)
                tasks.append((None, Path(path.name)))
            else:
                tasks.append((path, Path(path.name)))
        else:
            print(f"[error] {raw}: no such file or directory")
            tasks.append((None, Path(raw)))
    return tasks


def destination_path(src: Path, rel: Path, output: Path | None, single_file: bool) -> Path:
    if output is None:
        return src.with_suffix(".dds")
    if single_file and output.suffix.lower() == ".dds" and not output.is_dir():
        return output
    return output / rel.with_suffix(".dds")


def convert_one(Image, src: Path, dest: Path, args) -> str:
    with Image.open(src) as opened:
        opened.load()
        info = opened.info
        if opened.mode in ("RGBA", "LA", "PA") or "transparency" in info:
            img = opened.convert("RGBA")
        else:
            img = opened.convert("RGB")
        original_size = img.size

    transparent = has_transparency(img)
    fmt = choose_format(args.format, src, transparent)
    img = prepare_image(Image, img, fmt, args.flip_green, args.max_size, src)

    if args.format == "auto" and src.stem.lower().endswith("_luma"):
        print(
            f"[hint] {src}: BC6H is recommended for HDR _luma textures; "
            f"this converter wrote {fmt.upper()} (see Asset Tools docs)"
        )

    w, h = img.size
    if (w & (w - 1)) != 0 or (h & (h - 1)) != 0:
        print(f"[warn] {src}: dimensions {w}x{h} are not powers of two")

    levels = build_mip_chain(Image, img, args.no_mips)
    dds = encode_dds(levels, fmt)

    dest.parent.mkdir(parents=True, exist_ok=True)
    fd, tmp_name = tempfile.mkstemp(prefix=dest.name + ".", suffix=".tmp", dir=dest.parent)
    os.close(fd)
    try:
        Path(tmp_name).write_bytes(dds)
        os.replace(tmp_name, dest)
    finally:
        if os.path.exists(tmp_name):
            os.unlink(tmp_name)

    src_size = f"{original_size[0]}x{original_size[1]}"
    dst_size = f"{w}x{h}"
    size_note = f"{dst_size}" if src_size == dst_size else f"{src_size} -> {dst_size}"
    return f"{fmt.upper()}, {size_note}, {len(levels)} mip(s)"


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(
        description="Convert textures to engine-compatible DDS (DXT1/DXT3/DXT5/BC5 with mipmaps)."
    )
    parser.add_argument("inputs", nargs="+", help="source image files or directories")
    parser.add_argument("-o", "--output", help="output directory (or .dds path for one file)")
    parser.add_argument(
        "--format",
        choices=["auto", "dxt1", "dxt3", "dxt5", "bc5"],
        default="auto",
        help="compression format (auto: _norm/_hmap -> bc5, alpha -> dxt5, else dxt1)",
    )
    parser.add_argument("--flip-green", action="store_true", help="invert green channel (OpenGL -> DirectX normal maps)")
    parser.add_argument("--max-size", type=int, default=MAX_IMAGE_SIZE, help="maximum width/height in pixels (default 8192)")
    parser.add_argument("--no-mips", action="store_true", help="write only the top mip level (not recommended)")
    parser.add_argument("--recursive", action="store_true", help="recurse into input directories")
    parser.add_argument("--force", action="store_true", help="overwrite existing output files")
    args = parser.parse_args(argv)

    if args.max_size < 1 or args.max_size > MAX_IMAGE_SIZE:
        die(f"--max-size must be between 1 and {MAX_IMAGE_SIZE}")

    Image = import_pillow()
    if not pillow_has_compressed_dds(Image):
        die("this Pillow build lacks compressed DDS writing (install/upgrade Pillow to 13.x)")

    output = Path(args.output) if args.output else None
    single_file = False
    inputs = args.inputs
    if output and len(inputs) == 1 and Path(inputs[0]).is_file() and output.suffix.lower() == ".dds":
        single_file = True

    tasks = collect_inputs(inputs, args.recursive)
    ok = 0
    skipped = 0
    failed = 0

    for src, rel in tasks:
        if src is None:
            failed += 1
            continue
        dest = destination_path(src, rel, output, single_file)
        if dest.exists() and dest.resolve() == src.resolve():
            print(f"[skip] {src}: output would overwrite the source")
            skipped += 1
            continue
        if dest.exists() and not args.force:
            print(f"[skip] {src}: {dest} exists (use --force)")
            skipped += 1
            continue
        try:
            details = convert_one(Image, src, dest, args)
            print(f"[ok] {src} -> {dest} ({details})")
            ok += 1
        except Exception as exc:
            print(f"[error] {src}: {exc}", file=sys.stderr)
            failed += 1

    print(f"Done: {ok} converted, {skipped} skipped, {failed} failed")
    return 1 if failed else 0


if __name__ == "__main__":
    raise SystemExit(main())
