#!/usr/bin/env python3
"""Check LZ4 packed maps of the map tools (pxlz4, -lz4, -nolz4).

Requires a devkit (--tools <devkit-dir>) with pxcsg, pxbsp, pxvis, pxrad and
pxlz4. The test map embeds a texture of a generated WAD, no game assets are needed.
"""
import argparse
import os
import pathlib
import random
import struct
import subprocess
import tempfile
import zlib

LUMP_TEXTURES = 2


def check(condition, message):
    if not condition:
        raise SystemExit(f"FAILED: {message}")


def run(tools, cwd, tool, *args, ok=True):
    result = subprocess.run([str(tools / tool), *args], cwd=cwd, text=True, errors="replace",
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    check((result.returncode == 0) == ok, f"{tool} {' '.join(args)} returned {result.returncode}\n{result.stdout}")
    return result.stdout


def miptex(name, size=64):
    rng = random.Random(name)
    head = name.encode().ljust(16, b"\0") + struct.pack("<2I", size, size)
    offsets, body = [], b""
    for level in range(4):
        offsets.append(40 + len(body))
        body += bytes(rng.randrange(256) for _ in range((size >> level) ** 2))
    palette = bytes(rng.randrange(256) for _ in range(768))
    return head + struct.pack("<4I", *offsets) + body + struct.pack("<H", 256) + palette + b"\0\0"


def write_wad(path, name):
    data = miptex(name)
    directory = struct.pack("<3i4B16s", 12, len(data), len(data), 0x43, 0, 0, 0, name.encode())
    path.write_bytes(struct.pack("<4s2i", b"WAD3", 1, 12 + len(data)) + data + directory)


def room(texture, wad):
    r = 128
    walls = [((-r, -r, -r - 16), (r, r, -r)), ((-r, -r, r), (r, r, r + 16)), ((-r - 16, -r, -r), (-r, r, r)),
             ((r, -r, -r), (r + 16, r, r)), ((-r, -r - 16, -r), (r, -r, r)), ((-r, r, -r), (r, r + 16, r))]
    text = f'{{\n"classname" "worldspawn"\n"wad" "{wad}"\n'
    for (x0, y0, z0), (x1, y1, z1) in walls:
        faces = [
            (((x0, y0, z1), (x0, y1, z1), (x1, y1, z1)), "[ 1 0 0 0 ] [ 0 -1 0 0 ]"),
            (((x0, y1, z0), (x0, y0, z0), (x1, y0, z0)), "[ 1 0 0 0 ] [ 0 -1 0 0 ]"),
            (((x0, y1, z1), (x0, y0, z1), (x0, y0, z0)), "[ 0 1 0 0 ] [ 0 0 -1 0 ]"),
            (((x1, y1, z0), (x1, y0, z0), (x1, y0, z1)), "[ 0 1 0 0 ] [ 0 0 -1 0 ]"),
            (((x1, y1, z1), (x0, y1, z1), (x0, y1, z0)), "[ 1 0 0 0 ] [ 0 0 -1 0 ]"),
            (((x1, y0, z0), (x0, y0, z0), (x0, y0, z1)), "[ 1 0 0 0 ] [ 0 0 -1 0 ]"),
        ]
        text += "{\n"
        for points, axes in faces:
            text += " ".join("( %d %d %d )" % p for p in points) + f" {texture} {axes} 0 1 1\n"
        text += "}\n"
    text += '}\n{\n"classname" "info_player_start"\n"origin" "0 0 0"\n}\n'
    return text + '{\n"classname" "light"\n"origin" "0 0 64"\n"_light" "255 255 255 200"\n}\n'


def is_packed(path):
    return path.read_bytes()[:4] == b"PXLZ"


def compile_map(tools, folder, name, *options, rad=()):
    run(tools, folder, "pxcsg", "-threads", "1", "-format", "bsp30", "-wadinclude", "embed.wad", *options, name)
    run(tools, folder, "pxbsp", "-threads", "1", name)
    run(tools, folder, "pxvis", "-threads", "1", name)
    run(tools, folder, "pxrad", "-threads", "1", *rad, name)
    return folder / f"{name}.bsp"


def test_tool(tools, folder, plain):
    data = plain.read_bytes()
    ofs, size = struct.unpack_from("<ii", data, 4 + LUMP_TEXTURES * 8)
    check(miptex("EMBEDDED")[40:4136] in data[ofs:ofs + size], "the texture is not embedded in the map")

    # data behind the last lump, as some maps carry their resources
    extra = data + b"PK\x03\x04" + random.Random(1).randbytes(300000) + bytes(700000)
    samples = {"map": data, "appended": extra, "tiny": b"\x1e\0\0\0", "empty": b"",
               "blocks": bytes(2 * 256 * 1024), "random": random.Random(2).randbytes(256 * 1024 + 1)}
    for name, content in samples.items():
        path = folder / f"{name}.bsp"
        path.write_bytes(content)
        os.utime(path, (1000000000, 1000000000))
        run(tools, folder, "pxlz4", path.name)
        packed = path.read_bytes()
        check(is_packed(path), f"{name}: not packed")
        check(struct.unpack_from("<QI", packed, 16) == (len(content), zlib.crc32(content)), f"{name}: wrong header")
        check(int(path.stat().st_mtime) == 1000000000, f"{name}: the file time was changed")
        run(tools, folder, "pxlz4", "-t", path.name)
        run(tools, folder, "pxlz4", path.name)
        check(path.read_bytes() == packed, f"{name}: packed twice")
        run(tools, folder, "pxlz4", "-d", "-o", f"{name}.out", path.name)
        check((folder / f"{name}.out").read_bytes() == content, f"{name}: unpacked data differs")
        run(tools, folder, "pxlz4", "-d", path.name)
        check(path.read_bytes() == content, f"{name}: unpacked data differs")

    run(tools, folder, "pxlz4", "-o", "packed.bsp", plain.name)
    packed = bytearray((folder / "packed.bsp").read_bytes())
    check(len(packed) < len(data), "the packed map is not smaller")
    rng = random.Random(3)
    for i in range(80):
        pos = i if i < 32 else rng.randrange(len(packed))
        broken = bytearray(packed)
        broken[pos] ^= 0x5A
        (folder / "broken.bsp").write_bytes(broken)
        if i < 4:
            run(tools, folder, "pxlz4", "-t", "broken.bsp", ok=False)
            continue
        # harmless changes exist (a match that points to the same bytes), wrong data must never come out
        result = subprocess.run([str(tools / "pxlz4"), "-d", "-o", "fixed.bsp", "broken.bsp"], cwd=folder, capture_output=True)
        check(result.returncode != 0 or (folder / "fixed.bsp").read_bytes() == data, f"damage at byte {pos} was not noticed")
    for size in (3, 31, 40, len(packed) - 1):
        (folder / "broken.bsp").write_bytes(packed[:size])
        run(tools, folder, "pxlz4", "-t", "broken.bsp", ok=False)
    (folder / "world.pxwm").write_bytes(b"PXWM")
    run(tools, folder, "pxlz4", "world.pxwm", ok=False)


def test_compilers(tools, folder, plain):
    data = plain.read_bytes()

    def unpacked(path):
        run(tools, folder, "pxlz4", "-d", "-o", "check.bsp", path.name)
        return (folder / "check.bsp").read_bytes()

    # packed at the end, packed from the first step on, both give the same map
    for name, options, rad in (("rad", (), ("-lz4",)), ("all", ("-lz4",), ())):
        (folder / f"{name}.map").write_text(room("EMBEDDED", "embed.wad"))
        path = compile_map(tools, folder, name, *options, rad=rad)
        check(is_packed(path), f"{name}: -lz4 was ignored")
        check(unpacked(path) == data, f"{name}: the packed map differs from the normal one")

    # an entity update keeps the state of the map, -nolz4 changes it
    run(tools, folder, "pxcsg", "-onlyents", "all")
    check(is_packed(folder / "all.bsp"), "-onlyents unpacked the map")
    run(tools, folder, "pxcsg", "-onlyents", "-nolz4", "all")
    check(not is_packed(folder / "all.bsp"), "-nolz4 was ignored")

    run(tools, folder, "pxrad", "-threads", "1", "-lz4", "-compat", "goldsrc", "all")
    check(not is_packed(folder / "all.bsp"), "a GoldSrc map was packed")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--tools", type=pathlib.Path, required=True)
    tools = parser.parse_args().tools.resolve()

    with tempfile.TemporaryDirectory() as temp:
        # the tools take the folder above "maps" as the game directory
        folder = pathlib.Path(temp) / "game" / "maps"
        folder.mkdir(parents=True)
        write_wad(folder.parent / "embed.wad", "EMBEDDED")
        (folder.parent / "gameinfo.txt").write_text('basedir "game"\ngamedir "game"\n')
        (folder / "lights.rad").write_text("")
        (folder / "plain.map").write_text(room("EMBEDDED", "embed.wad"))
        plain = compile_map(tools, folder, "plain")
        check(not is_packed(plain), "maps are packed without -lz4")
        test_tool(tools, folder, plain)
        test_compilers(tools, folder, plain)
    print("OK")


if __name__ == "__main__":
    main()
