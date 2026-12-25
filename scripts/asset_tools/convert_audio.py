#!/usr/bin/env python3
"""Convert sound effects and music to supported engine audio formats.

Wraps ffmpeg/ffprobe. Targets:
  wav  - PCM (8/16-bit), mono/stereo
  mp3  - MPEG Layer III with ID3v2.4 tags (engine does not support ID3v1)
  ogg  - Ogg Vorbis, mono/stereo
  opus - Ogg Opus, mono/stereo (48 kHz internally)
  flac - FLAC with 16 bit, mono/stereo
"""

from __future__ import annotations

import argparse
import json
import shutil
import subprocess
import sys
from pathlib import Path
from typing import NoReturn

SOURCE_EXTS = {
    ".wav", ".mp3", ".ogg", ".opus", ".flac", ".m4a", ".aac", ".wma",
    ".aif", ".aiff", ".ape", ".mka",
}
TARGETS = {"wav": ".wav", "mp3": ".mp3", "ogg": ".ogg", "opus": ".opus", "flac": ".flac"}


def die(message: str, code: int = 2) -> NoReturn:
    print(f"error: {message}", file=sys.stderr)
    raise SystemExit(code)


def require_ffmpeg() -> str:
    ffmpeg = shutil.which("ffmpeg")
    if not ffmpeg:
        die("ffmpeg was not found in PATH (install ffmpeg / ffmpeg.exe)")
    return ffmpeg


def probe_channels(src: Path) -> int | None:
    ffprobe = shutil.which("ffprobe")
    if not ffprobe:
        return None
    cmd = [
        ffprobe, "-v", "error", "-select_streams", "a:0",
        "-show_entries", "stream=channels", "-of", "json", str(src),
    ]
    try:
        result = subprocess.run(cmd, capture_output=True, text=True, check=False)
        if result.returncode != 0:
            return None
        data = json.loads(result.stdout or "{}")
        streams = data.get("streams") or []
        if not streams:
            return None
        return int(streams[0].get("channels", 0)) or None
    except (ValueError, json.JSONDecodeError):
        return None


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
            tasks.append((path, Path(path.name)))
        else:
            print(f"[error] {raw}: no such file or directory")
            tasks.append((None, Path(raw)))
    return tasks


def destination_path(src: Path, rel: Path, output: Path | None, fmt: str, single_file: bool) -> Path:
    ext = TARGETS[fmt]
    if output is None:
        return src.with_suffix(ext)
    if single_file and output.suffix.lower() == ext and not output.is_dir():
        return output
    return output / rel.with_suffix(ext)


def resolve_channels(src: Path, setting: str) -> int | None:
    if setting != "auto":
        return int(setting)
    channels = probe_channels(src)
    if channels is not None and channels > 2:
        print(f"[warn] {src}: {channels} channels downmixed to stereo")
        return 2
    return None


def build_command(ffmpeg: str, src: Path, dest: Path, args, channels: int | None):
    cmd = [ffmpeg, "-hide_banner", "-loglevel", "error", "-nostdin", "-y", "-i", str(src)]
    if channels:
        cmd += ["-ac", str(channels)]
    cmd += ["-vn", "-sn", "-dn"]

    fmt = args.format
    if fmt == "wav":
        codec = "pcm_u8" if args.bit_depth == 8 else "pcm_s16le"
        cmd += ["-c:a", codec, "-f", "wav"]
    elif fmt == "mp3":
        bitrate = args.bitrate or "192k"
        cmd += [
            "-c:a", "libmp3lame", "-b:a", bitrate,
            "-id3v2_version", "4", "-write_id3v1", "0", "-f", "mp3",
        ]
    elif fmt == "ogg":
        cmd += ["-c:a", "libvorbis"]
        if args.bitrate:
            cmd += ["-b:a", args.bitrate]
        else:
            cmd += ["-q:a", str(args.ogg_quality)]
        cmd += ["-f", "ogg"]
    elif fmt == "opus":
        bitrate = args.bitrate or "128k"
        cmd += ["-c:a", "libopus", "-b:a", bitrate, "-f", "ogg"]
    elif fmt == "flac":
        cmd += ["-c:a", "flac", "-sample_fmt", "s16", "-f", "flac"]
    else:
        raise ValueError(f"unknown format {fmt}")

    cmd.append(str(dest))
    return cmd


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description="Convert audio assets with ffmpeg.")
    parser.add_argument("inputs", nargs="+", help="source audio files or directories")
    parser.add_argument("-o", "--output", help="output directory (or target path for one file)")
    parser.add_argument("--format", choices=list(TARGETS), default="ogg", help="output format (default: ogg)")
    parser.add_argument("--bitrate", help="bitrate for mp3/opus/ogg (e.g. 192k); default mp3 192k, opus 128k")
    parser.add_argument("--ogg-quality", type=int, default=6, help="Vorbis quality 0-10 when --bitrate is not set (default 6)")
    parser.add_argument("--bit-depth", choices=[8, 16], type=int, default=16, help="WAV PCM bit depth (default 16)")
    parser.add_argument("--channels", choices=["auto", "1", "2"], default="auto", help="output channel count (auto keeps mono/stereo, downmixes >2)")
    parser.add_argument("--recursive", action="store_true", help="recurse into input directories")
    parser.add_argument("--force", action="store_true", help="overwrite existing output files")
    args = parser.parse_args(argv)

    if not 0 <= args.ogg_quality <= 10:
        die("--ogg-quality must be between 0 and 10")

    ffmpeg = require_ffmpeg()
    output = Path(args.output) if args.output else None
    single_file = False
    if output and len(args.inputs) == 1 and Path(args.inputs[0]).is_file() and output.suffix.lower() == TARGETS[args.format]:
        single_file = True

    tasks = collect_inputs(args.inputs, args.recursive)
    ok = skipped = failed = 0

    for src, rel in tasks:
        if src is None:
            failed += 1
            continue
        dest = destination_path(src, rel, output, args.format, single_file)
        if dest.exists() and dest.resolve() == src.resolve():
            print(f"[skip] {src}: output would overwrite the source")
            skipped += 1
            continue
        if dest.exists() and not args.force:
            print(f"[skip] {src}: {dest} exists (use --force)")
            skipped += 1
            continue
        dest.parent.mkdir(parents=True, exist_ok=True)
        channels = resolve_channels(src, args.channels)
        cmd = build_command(ffmpeg, src, dest, args, channels)
        try:
            result = subprocess.run(cmd, capture_output=True, text=True, check=False)
        except OSError as exc:
            print(f"[error] {src}: {exc}", file=sys.stderr)
            failed += 1
            continue
        if result.returncode != 0:
            message = (result.stderr or result.stdout).strip().replace("\n", " | ")
            print(f"[error] {src}: ffmpeg failed: {message}", file=sys.stderr)
            failed += 1
            continue
        print(f"[ok] {src} -> {dest} ({args.format})")
        ok += 1

    print(f"Done: {ok} converted, {skipped} skipped, {failed} failed")
    return 1 if failed else 0


if __name__ == "__main__":
    raise SystemExit(main())
