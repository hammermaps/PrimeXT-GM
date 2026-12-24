---
sidebar_position: 2
---
# pxlz4
Packs finished `.bsp` maps with LZ4 and unpacks them again. A packed map keeps its name and is loaded like any other map: the engine unpacks it while reading, on the server and on the client. The tool is in the `sdk/` directory next to the game directory.

The whole file is packed, not only the parts the game knows. Embedded textures, lighting, the PrimeXT data and anything appended to the file are the same byte for byte after unpacking, so the tool also works for maps from other authors.

## Usage

```sh
pxlz4 mymap.bsp                  # pack in place
pxlz4 maps/*.bsp                 # pack several maps
pxlz4 -d mymap.bsp               # unpack
pxlz4 -o packed.bsp mymap.bsp    # write to another file
pxlz4 -t mymap.bsp               # check a packed map, writes nothing
```

The map compilers can write packed maps directly. `-lz4` with `pxrad` packs the result; the option is also available for `pxcsg`, `pxbsp` and `pxvis`. A map that is already packed stays packed, for example after `pxcsg -onlyents`, until a tool gets `-nolz4`.

## What to expect

| Map | Size | Packed |
| --- | --- | --- |
| `terrain_test` | 50.8 MB | 3.4 MB |
| `env_sky` | 2.1 MB | 53 KB |
| small test maps | under 1.3 MB | 10 to 44 % |

Packing saves disk space and download size. It does not change the frame rate or the memory use, and the loading time stays about the same.

## Limits

- Only PrimeXT with its own engine build loads packed maps. GoldSrc, other Xash3D builds and map viewers can't read them: unpack a map before you use it there. The compilers refuse to pack maps with `-compat goldsrc`.
- HLAM opens packed maps. HammerTime does not.
- PXWM maps are always compressed and don't need the tool.
- Files are limited to 2 GB.

## File format

A packed map is a `PXLZ` container. All fields are little-endian.

| Offset | Type | Content |
| --- | --- | --- |
| 0 | `char[4]` | `PXLZ` |
| 4 | `uint16` | version, 1 |
| 6 | `uint16` | header size, 32 |
| 8 | `uint32` | uncompressed size of a block, the tools use 256 KB |
| 12 | `uint32` | number of blocks |
| 16 | `uint64` | uncompressed size of the file |
| 24 | `uint32` | CRC32 of the uncompressed file |
| 28 | `uint32` | CRC32 of the size table |

The header is followed by the size table (one `uint32` with the stored size per block) and the blocks. Each block is an independent raw LZ4 block, a block that does not shrink is stored unchanged. That allows the engine to read the header and the entities of a map without unpacking all of it.
