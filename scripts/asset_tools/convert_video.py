#!/usr/bin/env python3
"""Convert video assets to containers documented for func_screenmovie.

Wraps ffmpeg and encodes yuv420p video with even dimensions:
  webm - VP9 + Opus (recommended for file size)
  mp4  - H.264 + AAC (broad compatibility)
  avi  - MPEG-4 Part 2 + MP3 (legacy fallback)
"""

from __future__ import annotations

import argparse
import shutil
import subprocess
import sys
from pathlib import Path
from typing import NoReturn

SOURCE_EXTS = {
    ".avi", ".mp4", ".webm", ".mkv", ".mov", ".wmv", ".mpg", ".mpeg",
    ".ogv", ".flv", ".m4v", ".ts", ".m2ts",
}
TARGETS = {"webm": ".webm", "mp4": ".mp4", "avi": ".avi"}


def die(message: str, code: int = 2) -> NoReturn:
    print(f"error: {message}", file=sys.stderr)
    raise SystemExit(code)


def require_ffmpeg() -> str:
    ffmpeg = shutil.which("ffmpeg")
    if not ffmpeg:
        die("ffmpeg was not found in PATH (install ffmpeg / ffmpeg.exe)")
    return ffmpeg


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


def build_command(ffmpeg: str, src: Path, dest: Path, args):
    cmd = [ffmpeg, "-hide_banner", "-loglevel", "error", "-nostdin", "-y", "-i", str(src)]
    cmd += ["-map", "0:v:0"]
    if args.no_audio:
        cmd += ["-an"]
    else:
        cmd += ["-map", "0:a:0?"]
    cmd += ["-sn", "-dn"]
    cmd += ["-vf", "pad=ceil(iw/2)*2:ceil(ih/2)*2", "-pix_fmt", "yuv420p"]

    fmt = args.format
    if fmt == "webm":
        crf = args.crf if args.crf is not None else 32
        cmd += ["-c:v", "libvpx-vp9", "-b:v", "0", "-crf", str(crf), "-row-mt", "1", "-deadline", "good", "-cpu-used", "2"]
        if not args.no_audio:
            cmd += ["-c:a", "libopus", "-b:a", args.audio_bitrate]
        cmd += ["-f", "webm"]
    elif fmt == "mp4":
        crf = args.crf if args.crf is not None else 20
        cmd += ["-c:v", "libx264", "-preset", args.preset, "-crf", str(crf), "-movflags", "+faststart"]
        if not args.no_audio:
            cmd += ["-c:a", "aac", "-b:a", args.audio_bitrate]
        cmd += ["-f", "mp4"]
    elif fmt == "avi":
        cmd += ["-c:v", "mpeg4", "-q:v", str(args.avi_quality)]
        if not args.no_audio:
            cmd += ["-c:a", "libmp3lame", "-b:a", "192k"]
        cmd += ["-f", "avi"]
    else:
        raise ValueError(f"unknown format {fmt}")

    cmd.append(str(dest))
    return cmd


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description="Convert video assets for func_screenmovie with ffmpeg.")
    parser.add_argument("inputs", nargs="+", help="source video files or directories")
    parser.add_argument("-o", "--output", help="output directory (or target path for one file)")
    parser.add_argument("--format", choices=list(TARGETS), default="webm", help="output container (default: webm)")
    parser.add_argument("--crf", type=int, help="quality for webm/mp4 (default: webm 32, mp4 20; lower is better)")
    parser.add_argument("--preset", default="medium", help="x264 preset for mp4 (default: medium)")
    parser.add_argument("--avi-quality", type=int, default=5, help="MPEG-4 qscale for avi, 1-31 (default 5)")
    parser.add_argument("--audio-bitrate", default="128k", help="Opus/AAC audio bitrate (default 128k)")
    parser.add_argument("--no-audio", action="store_true", help="strip the audio track")
    parser.add_argument("--recursive", action="store_true", help="recurse into input directories")
    parser.add_argument("--force", action="store_true", help="overwrite existing output files")
    args = parser.parse_args(argv)

    if args.crf is not None and not 0 <= args.crf <= 63:
        die("--crf must be between 0 and 63")
    if not 1 <= args.avi_quality <= 31:
        die("--avi-quality must be between 1 and 31")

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
        cmd = build_command(ffmpeg, src, dest, args)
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
