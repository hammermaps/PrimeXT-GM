#!/usr/bin/env python3
"""Validate PrimeXT asset files against documented engine limits.

Scans paths recursively and checks textures, audio, video, models and WAD
headers. Prints ERROR/WARN diagnostics and exits 1 when errors are found
(or when warnings are present with --strict).
"""

from __future__ import annotations

import argparse
import json
import shutil
import struct
import subprocess
import sys
from pathlib import Path

MAX_IMAGE_SIZE = 8192
MAX_DDS_MIPS = 16

IMAGE_EXTS = {".dds", ".tga", ".png", ".bmp", ".ktx2"}
UNSUPPORTED_IMAGE_EXTS = {".jpg", ".jpeg", ".pcx", ".gif", ".webp", ".tif", ".tiff"}
AUDIO_EXTS = {".wav", ".mp3", ".ogg", ".opus"}
UNSUPPORTED_AUDIO_EXTS = {
    ".flac", ".wma", ".aac", ".m4a", ".aiff", ".aif", ".ape", ".mka",
    ".mid", ".midi", ".mod", ".xm", ".it", ".s3m",
}
VIDEO_EXTS = {".avi", ".mp4", ".webm"}
UNSUPPORTED_VIDEO_EXTS = {".mkv", ".mov", ".wmv", ".mpg", ".mpeg", ".ogv", ".flv", ".m4v", ".ts", ".m2ts"}

DXGI_FORMATS = {
    79: "BC4_TYPELESS", 80: "BC4_UNORM", 81: "BC4_SNORM",
    82: "BC5_TYPELESS", 83: "BC5_UNORM", 84: "BC5_SNORM",
    94: "BC6H_TYPELESS", 95: "BC6H_UF16", 96: "BC6H_SF16",
    97: "BC7_TYPELESS", 98: "BC7_UNORM", 99: "BC7_UNORM_SRGB",
}
FOURCC_FORMATS = {
    b"DXT1": "DXT1", b"DXT2": "DXT2", b"DXT3": "DXT3", b"DXT4": "DXT4", b"DXT5": "DXT5",
    b"ATI2": "ATI2", b"BC5S": "BC5S", b"BC4S": "BC4S", b"BC4U": "BC4U",
}
KTX2_FORMATS = {
    139: "BC4_UNORM", 140: "BC4_SNORM", 141: "BC5_UNORM", 142: "BC5_SNORM",
    143: "BC6H_UFLOAT", 144: "BC6H_SFLOAT", 145: "BC7_UNORM", 146: "BC7_SRGB",
}
KTX2_MAGIC = bytes([0xAB, 0x4B, 0x54, 0x58, 0x20, 0x32, 0x30, 0xBB, 0x0D, 0x0A, 0x1A, 0x0A])


class Report:
    def __init__(self):
        self.errors = []
        self.warnings = []
        self.checked = 0

    def error(self, path: Path, message: str) -> None:
        self.errors.append((path, message))

    def warn(self, path: Path, message: str) -> None:
        self.warnings.append((path, message))


def ffprobe_stream(path: Path):
    ffprobe = shutil.which("ffprobe")
    if not ffprobe:
        return None, "ffprobe not found"
    cmd = [
        ffprobe, "-v", "error", "-show_entries",
        "stream=codec_type,codec_name,channels,pix_fmt", "-of", "json", str(path),
    ]
    try:
        result = subprocess.run(cmd, capture_output=True, text=True, check=False)
    except OSError as exc:
        return None, str(exc)
    if result.returncode != 0:
        return None, (result.stderr or result.stdout).strip()
    try:
        return json.loads(result.stdout or "{}"), None
    except json.JSONDecodeError as exc:
        return None, str(exc)


def check_size(report: Report, path: Path, width: int, height: int, label: str) -> None:
    if width <= 0 or height <= 0:
        report.error(path, f"{label}: invalid dimensions {width}x{height}")
    elif width > MAX_IMAGE_SIZE or height > MAX_IMAGE_SIZE:
        report.error(path, f"{label}: {width}x{height} exceeds {MAX_IMAGE_SIZE}x{MAX_IMAGE_SIZE}")


def check_dds(report: Report, path: Path, data: bytes) -> None:
    if len(data) < 128 or data[:4] != b"DDS ":
        report.error(path, "invalid DDS header")
        return
    header_size = struct.unpack_from("<I", data, 4)[0]
    if header_size != 124:
        report.error(path, f"unexpected DDS header size {header_size}")
    flags, height, width = struct.unpack_from("<III", data, 8)
    check_size(report, path, width, height, "DDS")
    mip_count = struct.unpack_from("<I", data, 28)[0] if flags & 0x20000 else 1
    if mip_count > MAX_DDS_MIPS:
        report.error(path, f"DDS mip count {mip_count} exceeds DDS_MAX_MIPS ({MAX_DDS_MIPS})")
    elif mip_count <= 1 and max(width, height) > 4:
        report.warn(path, "DDS has no mipmaps; enable mip map generation")

    pf_flags = struct.unpack_from("<I", data, 80)[0]
    fourcc = data[84:88]
    compression = "uncompressed"
    if pf_flags & 0x4:  # DDSD_FOURCC
        if fourcc == b"DX10":
            if len(data) < 148:
                report.error(path, "DDS DX10 header is truncated")
                return
            dxgi = struct.unpack_from("<I", data, 128)[0]
            name = DXGI_FORMATS.get(dxgi)
            if not name:
                report.error(path, f"unsupported DDS DX10 format {dxgi}")
                return
            compression = name
        else:
            name = FOURCC_FORMATS.get(fourcc)
            if not name:
                report.error(path, f"unsupported DDS FourCC {fourcc!r}")
                return
            compression = name
    else:
        bit_count = struct.unpack_from("<I", data, 88)[0]
        if pf_flags & 0x20000 or pf_flags & 0x80000:  # DDS_LUMINANCE / DDS_DUDV
            report.error(path, "unsupported uncompressed DDS pixel flags (luminance/DUDV)")
        elif bit_count not in (8, 24, 32):
            report.error(path, f"unsupported uncompressed DDS bit depth {bit_count}")
        else:
            compression = f"uncompressed {bit_count}-bit"

    stem = path.stem.lower()
    if stem.endswith("_norm") and compression not in ("BC5_UNORM", "BC5_SNORM", "BC5_TYPELESS", "BC7_UNORM", "BC7_UNORM_SRGB", "BC7_TYPELESS", "ATI2", "BC5S"):
        report.warn(path, f"normal map uses {compression}; BC5 or BC7 is recommended")
    if stem.endswith("_luma") and compression not in ("BC6H_UF16", "BC6H_SF16", "BC6H_TYPELESS"):
        report.warn(path, f"_luma texture uses {compression}; BC6H is recommended for HDR luma")


def check_tga(report: Report, path: Path, data: bytes) -> None:
    if len(data) < 18:
        report.error(path, "TGA header is truncated")
        return
    _id_len, cmap_type, image_type = struct.unpack_from("<BBB", data, 0)
    _first, cmap_len, cmap_depth = struct.unpack_from("<HHB", data, 5)
    width, height = struct.unpack_from("<HH", data, 12)
    bpp = data[16]
    check_size(report, path, width, height, "TGA")
    if image_type not in (1, 2, 3, 9, 10, 11):
        report.error(path, f"unsupported TGA image type {image_type}")
        return
    if image_type in (1, 9):
        if bpp != 8 or cmap_depth not in (24, 32):
            report.error(path, "colormapped TGA must use 8-bit indices and 24/32-bit palette")
    elif image_type in (2, 10):
        if bpp not in (24, 32):
            report.error(path, f"truecolor TGA must be 24/32-bit (found {bpp}-bit)")
    elif image_type in (3, 11):
        if bpp not in (8, 16):
            report.error(path, f"grayscale TGA must be 8/16-bit (found {bpp}-bit)")
    if cmap_type == 1 and cmap_len == 0:
        report.error(path, "TGA color map declared but empty")


def check_png(report: Report, path: Path, data: bytes) -> None:
    if len(data) < 33 or data[:8] != b"\x89PNG\r\n\x1a\n":
        report.error(path, "invalid PNG signature")
        return
    length, chunk_type = struct.unpack_from(">I4s", data, 8)
    if chunk_type != b"IHDR" or length != 13:
        report.error(path, "PNG does not start with a valid IHDR chunk")
        return
    width, height, bit_depth, color_type, compression, filter_method, interlace = struct.unpack_from(">IIBBBBB", data, 16)
    check_size(report, path, width, height, "PNG")
    if interlace != 0:
        report.error(path, f"interlaced PNG (Adam7, type {interlace}) is not supported")
    if compression != 0 or filter_method != 0:
        report.error(path, "unsupported PNG compression/filter method")
    if color_type not in (0, 2, 3, 4, 6):
        report.error(path, f"unsupported PNG color type {color_type}")
    elif bit_depth == 8:
        pass
    elif bit_depth in (1, 2, 4) and color_type in (0, 3):
        pass
    else:
        report.error(path, f"unsupported PNG bit depth {bit_depth} for color type {color_type}")


def check_bmp(report: Report, path: Path, data: bytes) -> None:
    if len(data) < 54 or data[:2] != b"BM":
        report.error(path, "invalid BMP header")
        return
    dib_size = struct.unpack_from("<I", data, 14)[0]
    if dib_size not in (40, 108, 124):
        report.error(path, f"unsupported BMP DIB header size {dib_size} (supported: 40, 108, 124)")
        return
    width, height = struct.unpack_from("<ii", data, 18)
    bpp = struct.unpack_from("<H", data, 28)[0]
    compression = struct.unpack_from("<I", data, 30)[0]
    check_size(report, path, abs(width), abs(height), "BMP")
    if bpp not in (1, 4, 8, 16, 24, 32):
        report.error(path, f"unsupported BMP bit depth {bpp}")
    if compression != 0 and not (compression == 3 and bpp == 32):
        report.error(path, f"unsupported BMP compression mode {compression}")


def check_ktx2(report: Report, path: Path, data: bytes) -> None:
    if len(data) < 80 or data[:12] != KTX2_MAGIC:
        report.error(path, "invalid KTX2 header")
        return
    vk_format = struct.unpack_from("<I", data, 12)[0]
    width, height, depth = struct.unpack_from("<III", data, 20)
    layer_count, face_count, level_count, supercompression = struct.unpack_from("<IIII", data, 32)
    check_size(report, path, width, height, "KTX2")
    if vk_format not in KTX2_FORMATS:
        report.error(path, f"unsupported KTX2 vkFormat {vk_format}")
    if supercompression != 0:
        report.error(path, f"KTX2 supercompression {supercompression} is not supported")
    if depth > 1:
        report.error(path, f"KTX2 pixelDepth {depth} is not supported")
    if face_count > 1:
        report.error(path, f"KTX2 faceCount {face_count} is not supported")
    if layer_count > 1:
        report.error(path, f"KTX2 layerCount {layer_count} is not supported")
    if level_count == 0:
        report.error(path, "KTX2 has no mip levels")


def check_image(report: Report, path: Path, data: bytes) -> None:
    ext = path.suffix.lower()
    if ext == ".dds":
        check_dds(report, path, data)
    elif ext == ".tga":
        check_tga(report, path, data)
    elif ext == ".png":
        check_png(report, path, data)
    elif ext == ".bmp":
        check_bmp(report, path, data)
    elif ext == ".ktx2":
        check_ktx2(report, path, data)
    elif ext == ".mdl":
        if len(data) < 8 or data[:4] != b"IDST":
            report.error(path, "invalid Studio model header (expected IDST)")
        else:
            version = struct.unpack_from("<i", data, 4)[0]
            if version != 10:
                report.error(path, f"unsupported Studio model version {version} (expected 10)")
    elif ext == ".spr":
        if len(data) < 8 or data[:4] != b"IDSP":
            report.error(path, "invalid sprite header (expected IDSP)")
        else:
            version = struct.unpack_from("<i", data, 4)[0]
            if version not in (1, 2, 32):
                report.error(path, f"unsupported sprite version {version}")
    elif ext == ".wad":
        if len(data) < 4 or data[:4] != b"WAD3":
            report.error(path, "invalid WAD header (expected WAD3)")


def check_wav(report: Report, path: Path, data: bytes) -> None:
    if len(data) < 12 or data[:4] != b"RIFF" or data[8:12] != b"WAVE":
        report.error(path, "invalid WAV header")
        return
    fmt = None
    pos = 12
    while pos + 8 <= len(data):
        chunk_id = data[pos:pos + 4]
        chunk_size = struct.unpack_from("<I", data, pos + 4)[0]
        pos += 8
        if chunk_id == b"fmt ":
            if pos + 16 > len(data):
                report.error(path, "truncated WAV fmt chunk")
                return
            tag, channels, _rate, _byte_rate, _align, bits = struct.unpack_from("<HHIIHH", data, pos)
            fmt = (tag, channels, bits)
            break
        pos += chunk_size + (chunk_size & 1)
    if fmt is None:
        report.error(path, "WAV has no fmt chunk")
        return
    tag, channels, bits = fmt
    if channels < 1 or channels > 2:
        report.error(path, f"WAV has {channels} channels; engine supports mono/stereo")
    if tag == 1:
        if bits not in (8, 16):
            report.error(path, f"WAV PCM bit depth {bits} is not supported (8/16-bit only)")
    elif tag == 85:
        pass  # MPEG Layer III in WAV is handled by the MP3 decoder
    else:
        report.error(path, f"unsupported WAV format tag {tag} (PCM=1 or MP3=85)")


def check_audio(report: Report, path: Path, data: bytes) -> None:
    ext = path.suffix.lower()
    if ext == ".wav":
        check_wav(report, path, data)
        return

    if ext == ".mp3":
        if len(data) >= 3 and data[:3] == b"ID3":
            version = data[3] if len(data) > 3 else 0
            if version != 4:
                report.warn(path, f"MP3 has ID3v2.{version}; convert to ID3v2.4 (engine rejects ID3v1/other versions)")
        if len(data) >= 128 and data[-128:-125] == b"TAG":
            report.error(path, "MP3 has ID3v1 tag; convert to ID3v2.4")

    info, probe_error = ffprobe_stream(path)
    if info is None:
        if probe_error == "ffprobe not found":
            report.warn(path, "ffprobe not available; skipped channel/codec checks")
        else:
            report.error(path, f"cannot probe audio: {probe_error}")
        return
    streams = [s for s in info.get("streams", []) if s.get("codec_type") == "audio"]
    if not streams:
        report.error(path, "no audio stream found")
        return
    stream = streams[0]
    codec = stream.get("codec_name", "unknown")
    channels = int(stream.get("channels", 0))
    if channels < 1 or channels > 2:
        report.error(path, f"audio has {channels} channels; engine supports mono/stereo")
    if ext == ".ogg" and codec != "vorbis":
        report.warn(path, f".ogg contains {codec}; use .opus for Opus files")
    if ext == ".opus" and codec != "opus":
        report.warn(path, f".opus contains {codec}; use .ogg for Vorbis files")


def check_video(report: Report, path: Path, data: bytes) -> None:
    del data
    info, probe_error = ffprobe_stream(path)
    if info is None:
        if probe_error == "ffprobe not found":
            return
        report.error(path, f"cannot probe video: {probe_error}")


def scan_file(report: Report, path: Path) -> None:
    ext = path.suffix.lower()
    if ext in UNSUPPORTED_IMAGE_EXTS:
        report.error(path, f"unsupported image extension {ext}; convert to DDS/TGA/PNG/BMP/KTX2")
        return
    if ext in UNSUPPORTED_AUDIO_EXTS:
        report.error(path, f"unsupported audio extension {ext}; convert with convert_audio.py")
        return
    if ext in UNSUPPORTED_VIDEO_EXTS:
        report.warn(path, f"video container {ext} is not documented; convert to .webm/.mp4/.avi")
        return

    if ext in IMAGE_EXTS or ext in (".mdl", ".spr", ".wad"):
        report.checked += 1
        try:
            with path.open("rb") as handle:
                data = handle.read()
        except OSError as exc:
            report.error(path, f"cannot read file: {exc}")
            return
        check_image(report, path, data)
        return

    if ext in AUDIO_EXTS:
        report.checked += 1
        try:
            data = path.read_bytes()
        except OSError as exc:
            report.error(path, f"cannot read file: {exc}")
            return
        check_audio(report, path, data)
        return

    if ext in VIDEO_EXTS:
        report.checked += 1
        check_video(report, path, b"")


def main(argv=None) -> int:
    global MAX_IMAGE_SIZE
    parser = argparse.ArgumentParser(description="Validate PrimeXT asset files.")
    parser.add_argument("paths", nargs="*", default=["game_dir"], help="files or directories to scan (default: game_dir)")
    parser.add_argument("--max-size", type=int, default=MAX_IMAGE_SIZE, help="maximum image width/height (default 8192)")
    parser.add_argument("--strict", action="store_true", help="treat warnings as failures")
    args = parser.parse_args(argv)

    if args.max_size < 1:
        print("error: --max-size must be positive", file=sys.stderr)
        return 2
    MAX_IMAGE_SIZE = args.max_size

    report = Report()
    paths = [Path(p) for p in args.paths]
    for path in paths:
        if path.is_file():
            scan_file(report, path)
        elif path.is_dir():
            for item in sorted(path.rglob("*")):
                if item.is_file():
                    scan_file(report, item)
        else:
            print(f"error: {path}: no such file or directory", file=sys.stderr)
            return 2

    for path, message in report.errors:
        print(f"ERROR: {path}: {message}")
    for path, message in report.warnings:
        print(f"WARN: {path}: {message}")

    print(f"Checked {report.checked} asset files: {len(report.errors)} error(s), {len(report.warnings)} warning(s)")
    if report.errors or (args.strict and report.warnings):
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
