#!/usr/bin/env python3
"""Convert the AI-generated PBR test PNG pack into PrimeXT DDS textures.

Source: game_dir/textures/pbr_test/*.png (512x512 reference sheet tiles).
Outputs into the textures root (game_dir/textures/):
  pbr_test.dds        base color / albedo (sRGB bytes, shader decodes sRGB)
  pbr_test_norm.dds   tangent-space normal map (linear, DirectX-style slots)
  pbr_test_pbr.dds    packed PBR map: R=smoothness, G=metalness, B=AO, A=specular
  pbr_test_luma.dds   emissive / self-illumination
  pbr_test_hmap.dds   height map for parallax mapping
  pbr_test_disp.dds   displacement source copy (not loaded by the engine)

The world shader samples the gloss/PBR map through colormap2D(), which decodes
RGB with ConvertSRGBToLinear() while leaving alpha untouched. The packed RGB
channels are therefore sRGB-encoded here so the shader receives the intended
linear smoothness/metalness/AO values; alpha stores the linear specular value.
"""

import argparse
import struct
from pathlib import Path

from PIL import Image

DDSD_CAPS = 0x1
DDSD_HEIGHT = 0x2
DDSD_WIDTH = 0x4
DDSD_PITCH = 0x8
DDSD_PIXELFORMAT = 0x1000
DDSD_MIPMAPCOUNT = 0x20000
DDPF_ALPHAPIXELS = 0x1
DDPF_RGB = 0x40
DDSCAPS_COMPLEX = 0x8
DDSCAPS_TEXTURE = 0x1000
DDSCAPS_MIPMAP = 0x400000


def downsample(im: Image.Image) -> Image.Image:
    w, h = im.size
    small = im.resize((max(1, w // 2), max(1, h // 2)), Image.Resampling.BOX)
    return small


def write_dds(path: Path, im: Image.Image) -> None:
    """Write uncompressed 32-bit BGRA DDS with a full box-filtered mip chain."""
    rgba = im.convert("RGBA")
    mips = [rgba]
    while mips[-1].size[0] > 1 or mips[-1].size[1] > 1:
        mips.append(downsample(mips[-1]))

    width, height = rgba.size
    flags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT | DDSD_PITCH
    if len(mips) > 1:
        flags |= DDSD_MIPMAPCOUNT
    caps1 = DDSCAPS_TEXTURE
    if len(mips) > 1:
        caps1 |= DDSCAPS_COMPLEX | DDSCAPS_MIPMAP

    header = bytearray()
    header += b"DDS "
    header += struct.pack("<7I", 124, flags, height, width, width * 4, 0, len(mips))
    header += b"\0" * 44  # reserved1 (11 DWORDs)
    header += struct.pack("<2I", 32, DDPF_RGB | DDPF_ALPHAPIXELS)
    header += struct.pack("<I", 0)  # fourCC
    header += struct.pack("<5I", 32, 0x00FF0000, 0x0000FF00, 0x000000FF, 0xFF000000)
    header += struct.pack("<5I", caps1, 0, 0, 0, 0)
    assert len(header) == 128, len(header)

    out = bytearray(header)
    for mip in mips:
        r, g, b, a = mip.split()
        data = bytearray(mip.size[0] * mip.size[1] * 4)
        idx = 0
        rp, gp, bp, ap = r.tobytes(), g.tobytes(), b.tobytes(), a.tobytes()
        for i in range(len(rp)):
            data[idx] = bp[i]
            data[idx + 1] = gp[i]
            data[idx + 2] = rp[i]
            data[idx + 3] = ap[i]
            idx += 4
        out += data
    path.write_bytes(out)


def srgb_encode(v: float) -> int:
    v = max(0.0, min(1.0, v))
    if v <= 0.0031308:
        s = 12.92 * v
    else:
        s = 1.055 * (v ** (1.0 / 2.4)) - 0.055
    return max(0, min(255, round(s * 255.0)))


def load_rgb(path: Path) -> Image.Image:
    return Image.open(path).convert("RGB")


def load_l(path: Path) -> Image.Image:
    return Image.open(path).convert("L")


def main() -> None:
    root = Path(__file__).resolve().parent.parent
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, default=root / "game_dir/textures/pbr_test",
                        help="directory containing the source PNG maps")
    parser.add_argument("--output", type=Path, default=root / "game_dir/textures",
                        help="directory for the converted DDS files (textures root)")
    parser.add_argument("--invert-normal-green", action="store_true",
                        help="invert normal-map green channel (OpenGL -> DirectX)")
    args = parser.parse_args()

    src = args.source
    out = args.output
    out.mkdir(parents=True, exist_ok=True)

    albedo = load_rgb(src / "base_color_albedo.png")
    normal = load_rgb(src / "normal_tangent_space.png")
    roughness = load_l(src / "roughness.png")
    metallic = load_l(src / "metallic.png")
    ao = load_l(src / "ambient_occlusion.png")
    specular = load_l(src / "specular.png")
    emissive = load_rgb(src / "emissive.png")
    height = load_l(src / "height.png")
    displacement = load_l(src / "displacement.png")

    width, height_px = albedo.size
    for name, im in (("normal", normal), ("roughness", roughness), ("metallic", metallic),
                     ("ao", ao), ("specular", specular), ("emissive", emissive),
                     ("height", height), ("displacement", displacement)):
        if im.size != (width, height_px):
            raise SystemExit(f"{name} map size {im.size} differs from albedo {albedo.size}")

    if args.invert_normal_green:
        r, g, b = normal.split()
        g = g.point(lambda x: 255 - x)
        normal = Image.merge("RGB", (r, g, b))

    packed = Image.new("RGBA", (width, height_px))
    rough_px = roughness.load()
    metal_px = metallic.load()
    ao_px = ao.load()
    spec_px = specular.load()
    packed_px = packed.load()
    for y in range(height_px):
        for x in range(width):
            smoothness = 1.0 - rough_px[x, y] / 255.0
            metalness = metal_px[x, y] / 255.0
            occlusion = ao_px[x, y] / 255.0
            spec = spec_px[x, y]
            packed_px[x, y] = (srgb_encode(smoothness), srgb_encode(metalness),
                               srgb_encode(occlusion), spec)

    write_dds(out / "pbr_test.dds", albedo)
    write_dds(out / "pbr_test_norm.dds", normal)
    write_dds(out / "pbr_test_pbr.dds", packed)
    write_dds(out / "pbr_test_luma.dds", emissive)
    write_dds(out / "pbr_test_hmap.dds", height)
    write_dds(out / "pbr_test_disp.dds", displacement)

    print(f"wrote pbr_test*.dds ({width}x{height_px}, uncompressed BGRA + mips) to {out}")


if __name__ == "__main__":
    main()
