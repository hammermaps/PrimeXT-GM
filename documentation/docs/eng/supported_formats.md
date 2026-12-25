---
sidebar_position: 11
description: Asset and data formats supported by the PrimeXT-GM engine, including BSP/PXED containers, models, textures, audio, video, materials and shaders.
---

# Supported Formats

This page lists the asset and data formats accepted by the PrimeXT-GM engine and game libraries, together with the important container and loading restrictions. Hard numeric limits (entity counts, map lumps, model bones, texture dimensions and similar) are collected in [Engine Limits](./engine_limits.md). Conversion helpers and recommended external tools are described in [Asset Tools](./asset_tools.md).

Asset lookup is case-insensitive, and external files override their embedded or WAD counterparts where the format supports it. Formats not listed here are not decoded by the engine; notable unsupported cases are listed at the end.

## Maps and BSP containers

| Format | Support |
|--------|---------|
| Quake BSP v29 | Accepted by the engine loader (`Q1BSP_VERSION`) for legacy Quake content |
| Half-Life BSP v30 | Primary map format written by `pxcsg`/`pxbsp` and loaded by PrimeXT (`HLBSP_VERSION`) |
| BSP2 (`QBSP2` magic) | Accepted by the engine loader for extended maps (`QBSP2_VERSION`) |
| XASH extra header v4 (`XASH`, 12 lumps) | Required for PrimeXT extended map data (lightmaps/deluxemaps, faceinfo, cubemaps, vertex normals, vertex lighting, world lights, `PXED`, vis light data, surface light data) |
| BSPX | Optional `BSPX` lump directory accepted after the BSP and XASH extra headers; used for additional named lumps |
| PXWM (`PXWM` magic, `.pxwm`) | Experimental v1 prototype (cell-based mesh/collision container). Loaded when `maps/<name>.bsp` is missing and `maps/<name>.pxwm` exists; built with `pxcsg -format pxwm` (direct) or `pxcsg` + `pxbsp -format pxwm`, then `pxvis` and `pxrad [-hdr]`. BSP30 remains the default and stable map path |

The standard 15 lumps follow the Quake/Half-Life layout (entities, planes, textures, vertexes, visibility, nodes, texinfo, faces, lighting, clipnodes, leafs, marksurfaces, edges, surfedges, models). The XASH extra header v4 adds 12 extra lumps:

| Index | Lump | Purpose |
|------:|------|---------|
| 0 | `LUMP_LIGHTVECS` | Deluxemap data |
| 1 | `LUMP_FACEINFO` | Landscape and lightmap resolution info |
| 2 | `LUMP_CUBEMAPS` | Cubemap description |
| 3 | `LUMP_VERTNORMALS` | Phong-shaded vertex normals |
| 4 | `LUMP_LEAF_LIGHTING` | Static vertex lighting |
| 5 | `LUMP_WORLDLIGHTS` | Virtual/real light list for in-game model relighting |
| 6 | `LUMP_EXTDATA_PRIMEXT` | PrimeXT `PXED` extension container (formerly `LUMP_COLLISION`) |
| 7 | `LUMP_AINODEGRAPH` | AI node graph (unused in P2/PrimeXT) |
| 8 | `LUMP_SHADOWMAP` | Direct-light shadow map (unused in P2/PrimeXT) |
| 9 | `LUMP_VERTEX_LIGHT` | Static vertex lighting data |
| 10 | `LUMP_VISLIGHTDATA` | Light visibility/face light data |
| 11 | `LUMP_SURFACE_LIGHT` | Model lightmapping |

The listed names are the PrimeXT/tool view of `xash3d/common/bspfile.h`; slot indices and layouts are identical in the engine view, which calls slots 10-11 `LUMP_UNUSED0`/`LUMP_UNUSED1` and retains the historical `LUMP_COLLISION` name for slot 6 (used by `PXED`).

Geometry rebuilds discard the extension lump; `pxvis` and `pxcsg -onlyents` preserve it. A full `pxrad` rebake without `-hdr` removes stale HDR chunks, while `-onlylights` preserves them (combining `-onlylights` with `-hdr` is an error).

### Building and converting PXWM maps

```sh
pxcsg -format pxwm mymap     # writes the bake file mymap.pxb
pxbsp mymap                  # writes mymap.pxwm and updates mymap.pxb
pxvis mymap
pxrad mymap                  # add -hdr for HDR lightmaps
```

Only `pxcsg` has to know the format. Instead of the option, the map can choose it with the worldspawn key `"_format" "pxwm"` (or `"bsp30"`); the command line wins over the key. The other tools detect the format from the newest file of the map (`mymap.pxb` or `mymap.bsp`), print it as `map format`, and apply the matching limits. A file extension or `-format pxwm|bsp30` selects it explicitly. Without any choice `pxcsg` builds a BSP30 map, and `pxbsp -format pxwm mymap` still converts its result.

`pxvis` and `pxrad` need the bake file `mymap.pxb` for the full visibility and radiosity run. The game does not use it, so do not ship it. Without it `pxrad` refuses to change a map that is already lit.

If the map leaks, `pxbsp` reports it and keeps the outside of the map: the map is larger and slower, but complete.

`pxcsg -onlyents mymap` replaces only the entities of a finished map and keeps its lighting.

Delete an old `mymap.bsp` before starting the map: the engine prefers a `.bsp` of the same name.

PXWM maps are always compressed with LZ4. BSP30 maps can be [packed as well](./tools/pxlz4.md).

An existing BSP map can be converted without its source. Lighting and embedded textures are kept:

```sh
pxbsp -convert mymap.bsp     # writes mymap.pxwm
```

Optional PXWM chunks written by these tools:

| Chunk | Contents |
|-------|----------|
| `HULL` | Clipping hulls for player and monster movement |
| `FACE` | Source faces with texture names, used for footstep and impact materials |
| `LMAP`, `LMUV` | Lightmap pages and lightmap coordinates. `LMUV` version 2 stores 16-bit light styles and is only written when a map uses styles above 255 |
| `AMBP` | Ambient light samples for models |
| `LSRC` | Light sources of the radiosity run |
| `MTEX` | Embedded textures |
| `MLIT` | Baked vertex light of static models (`env_static`), 8-bit and HDR |

Not transferred to PXWM yet: HDR light probes, lightmaps on static models and landscapes.

The server command `dump_entities` writes the state of all entities, including the texture and material below each one, to `entities_<map>.txt` in the game directory. It is useful for comparing two builds of a map.

### `PXED` extension container and HDR chunks

`PXED` is an explicitly serialized little-endian container stored in XASH extra lump 6:

- v1 header (24 bytes): magic `PXED`, version, header size, entry size, directory offset, chunk count.
- Directory entry (24 bytes): FourCC type, version, data offset, data length, flags, reserved zero.
- Offsets are 4-byte aligned, ranges must be non-overlapping and the total serialized size must fit a signed 32-bit offset. Unknown chunk types/versions are skipped by readers and preserved by writers that edit other chunks.

Chunks currently defined:

| Chunk | Version | Contents and limits |
|-------|---------|---------------------|
| `HLMP` | 1, 2 | Linear HDR lightmaps. Header carries sample format (`1` = RGB16F, three little-endian binary16 components), BSP face count, face table offset, face entry size (24), sample array offset and RGB sample count. Version 2 adds a binary32 decode scale at byte 24 (version 1 uses implicit scale 1). Readers accept both; writers emit version 2 with storage scale 0.25 and decode scale 4, extending the reconstructed range to 262016 while stored samples saturate at 65504. Each face has up to four light styles, width/height in luxels, original LDR `lightofs` for binding validation and four style bytes. Invalid bindings or malformed data cause fallback to the LDR lightmap lump. |
| `HPRB` | 1 | HDR spherical-harmonic light probes. 80-byte header (header size 80, visibility dimension 16, coverage bounds, BSP face/leaf counts, min/max spacing, node/probe/style/visibility counts, strides 36/28/112, reserved). Tables: nodes (support bounds + escape/first probe/count), probes (position, radius, style range, visibility offset), styles (style/category key + nine RGB FP32 SH coefficients = 112 bytes), visibility (row-major FP32 distances, 256 per probe). Validation covers ranges, finite values, style ordering, probe supports, enclosing bounds, escapes and max depth. Invalid probes fall back independently of valid lightmaps. |
| `HVLT` | 1 | Independent HDR vertex lighting. 24-byte header (format `1` = FP32 irradiance + FP32 world direction, model count, model entry size 272, model table offset 24, vertex payload offset, total lighting-vertex count). Each model entry holds a model CRC, lighting-vertex count/offset, up to four style bytes terminated by 255 and 32 MDL submodel offset pairs; each payload vertex stores four style records (RGB irradiance + XYZ direction, six floats / 24 bytes each). |

Authors of new chunks must keep the container versioned, validate all ranges on load and fall back to LDR when HDR data is rejected. Feature specifications and chunk layouts live in `plans/docs/hdr-*.md` in the local checkout.

## Models and sprites

| Format | Support and restrictions |
|--------|--------------------------|
| Studio model `.mdl` | `IDST` version 10 with `IDSQ` sequence groups; the primary animated model format. Supports body parts, submodels, sequence groups, bone controllers, attachments, pose parameters, bone weighting (up to 4 bones per vertex), external texture overrides and PrimeXT lighting extensions. See [Engine Limits](./engine_limits.md#models-and-sprites) for the numeric limits. |
| Quake alias model `.mdl` | `IDPO` version 6 (`xash3d/engine/alias.h`); accepted for legacy Quake content only. |
| Sprite `.spr` | `IDSP` versions 1 (Quake), 2 (Half-Life) and 32 (Xash3D 32-bit extension). Supports single frames, frame groups and Xash3D angled groups (8 directions), normal/additive/indexed-alpha/alpha-test draw types, oriented sprites and face culling. Version 2 uses the standard Half-Life float bounding radius and beam-length fields (`xash3d/engine/sprite.h`, `mod_sprite.c`); the legacy Xash3D integer face-culling marker (`facetype == 1`) in the beam-length field is still recognized for compatibility. HLAM edits IDSP version 2 sprites. |

Studio model textures are embedded as 8-bit palettized images; external texture replacement for models is described in [Working with Textures](./working_with_textures.md) and follows the `textures/<model>/<texture>[_suffix].tga|.dds` convention. Sprite frames are embedded in the `.spr` file and are not replaced by high-resolution external textures.

## Package archives (PAK / PXPK)

| Format | Support and restrictions |
|--------|--------------------------|
| Quake/GoldSrc `.pak` | Quake `PACK` archive: 12-byte little-endian header (`PACK`, directory offset, directory length) and 64-byte directory entries (`char name[56]` + 32-bit data offset and length). Filesystem mounts `.pak` archives and supports standard Quake/GoldSrc lookup order; HLAM opens, edits, extracts and creates them (paths up to 55 bytes, 32-bit offsets). |
| PrimeXT `.pxpak` | Extended `PXPK` version 1 archive used by PrimeXT/Xash3D (`xash3d/filesystem/pxpak.c`). Supports arbitrary relative paths up to 4096 bytes (was 64-bit offsets/sizes), per-entry stored, zlib (RFC 1950) or LZ4 compression, CRC32 of every entry and of the directory, and an asset-type hint for shaders, normal maps, textures, Studio models, sprites, maps, sounds, scripts, text and binary data. The filesystem mounts `.pxpak` files in the archive search path and serves both stored and compressed entries, including streamed `Open`/`Seek`/`Read` and `LoadFile`. |

`PXPK` header (64 bytes, little-endian): `char ident[4] = "PXPK"`, `uint16 version = 1`, `uint16 header_size = 64`, `uint32 flags = 0`, `uint32 entry_count`, `uint64 directory_offset`, `uint64 directory_size`, `uint32 directory_crc32`, followed by reserved zero fields. Each directory entry starts with a 48-byte header (`flags`, compression method `0=stored`/`1=zlib`/`2=LZ4`, asset-type hint, CRC32 of uncompressed bytes, 64-bit data offset, stored size, uncompressed size, name length, reserved) followed by the path bytes (no NUL terminator). The writer emits the directory after entry data and verifies the directory CRC before accepting anything else. HLAM's PAK editor creates and edits both formats; the writer always writes atomically via a temporary file.

LZ4 entries hold a `PXLZ` container, the same one that [packed maps](./tools/pxlz4.md) use. LZ4 files are a little larger than zlib files but unpack several times faster. Engines from before this method refuse the whole archive, so use zlib for packages that older builds have to read.

## Images and textures

The engine image library (`xash3d/engine/common/imagelib/img_utils.c`) registers the following loaders:

| Extension | Format | Restrictions |
|-----------|--------|--------------|
| `.dds` | DirectDraw Surface | Compressed: DXT1/BC1, DXT2/DXT3/BC3, DXT4/DXT5/BC3 and DX10 extensions BC4 (UNORM/SNORM), BC5 (UNORM/SNORM/ATI2), BC6H (UF16/SF16) and BC7 (UNORM/sRGB). Also uncompressed 24-bit BGR and 32-bit BGRA (8-bit single-channel data is accepted only without the luminance pixel flag). Supports mipmaps up to 16 levels, cubemaps and volume textures. Dimensions and total voxel count are capped at 8192x8192 (`IMAGE_MAXWIDTH`/`IMAGE_MAXHEIGHT`). This is the recommended format for replaced textures and HDR skyboxes (`_luma` can use BC6H). |
| `.tga` | Truevision TGA | Types 1/9 (8-bit colormapped with 256-entry 24/32-bit palette), 2/10 (24/32-bit RGB, uncompressed or RLE) and 3/11 (8/16-bit grayscale, uncompressed or RLE). Always decoded to RGBA32; maximum 8192x8192. |
| `.png` | PNG | Non-interlaced only (Adam7 is rejected). Color types greyscale, RGB, indexed, greyscale+alpha and RGBA; 8-bit sample depth, with 1/2/4-bit allowed only for greyscale/indexed. `tRNS` and `PLTE` chunks supported; output is RGBA32; maximum 8192x8192. |
| `.bmp` | Windows BMP | Windows headers of 40/108/124 bytes; uncompressed `BI_RGB` with 1/4/8-bit indexed or 16/24/32-bit truecolor pixels, plus 32-bit `BI_BITFIELDS`. No RLE/compressed BMP; maximum 8192x8192. |
| `.ktx2` | KTX2 | Only BC4 (UNORM/SNORM), BC5 (UNORM/SNORM), BC6H (UFLOAT/SFLOAT) and BC7 (UNORM/sRGB) `vkFormat` values. No supercompression (`supercompressionScheme` must be 0), at least one mip level (`levelCount >= 1`), `pixelDepth` 0 or 1, `faceCount` at most 1 and `layerCount` at most 1. Mip sizes must match the container data. The loader does not apply `Image_ValidSize()`, so keep KTX2 textures within the GPU/valid texture size limits yourself. |
| `.wad` | WAD3 archive | Used as a source texture archive by the map pipeline and engine WAD lookup (world/UI textures are baked into BSP `LUMP_TEXTURES` or supplied from WAD files on the search path). The runtime image loader path for `.wad` accepts only single-lump WAD3 player decals (`tempdecal.wad`, 256x256 max in that path). `pxmakewad` builds WAD3 archives from TGA/BMP/MIP images. |
| `.mip` | Quake MIP texture | Legacy Quake mip texture data. |
| `.mdl` / `.spr` | Embedded images | Image-loader paths for textures embedded in Studio models and sprite frames. |
| `.lmp`, `.fnt`, `.pal` | Legacy UI/font/palette | Menu images (`.lmp`), Half-Life console font (`.fnt`, 256x256-style qfont layout) and palette data (`.pal`). |

Skies (`gfx/env/<name><side>`) are searched as `.dds`, `.ktx2`, `.tga`, `.png` and `.bmp`, in this order.

External replaceable textures are looked up as `.tga` and `.dds` (`IMAGE_EXISTS` in `client/enginecallback.h`). For the naming convention, additional map suffixes (`_norm`, `_gloss`/`_pbr`, `_luma`, `_hmap`, `_detail`) and skybox/decals setup, see [Working with Textures](./working_with_textures.md). Generic image dimension limits are 8192x8192 in the engine loader, while the actual limit is also bounded by the GPU's `GL_MAX_TEXTURE_SIZE`. Textures are in sRGB space and converted by the renderer shader.

## Audio

The sound library registers five file formats for sound effects, speech and streaming music (`xash3d/engine/common/soundlib/snd_utils.c`):

| Extension | Support and restrictions |
|-----------|--------------------------|
| `.wav` | RIFF/WAVE PCM, mono or stereo, with 8, 16, 24 or 32 bit or 32-bit float samples. More than 16 bit are reduced to 16 when the file is loaded. MP3-in-WAV (tag 85) is also supported and redirected to the MP3 decoder. `cue ` and related loop markers are read when present. Compressed WAV formats (ADPCM etc.) are rejected. |
| `.mp3` | MPEG Audio Layer III decoded with mpg123, converted to 16-bit signed PCM. ID3v2.4 tags are supported; ID3v1 tags are not (the loader asks for conversion to ID3v2.4). |
| `.ogg` | Ogg Vorbis, 1 or 2 channels, decoded to 16-bit PCM. |
| `.opus` | Ogg Opus, 1 or 2 channels, always 48 kHz; decoded to 16-bit PCM and resampled by the engine as needed. |
| `.flac` | FLAC, 1 or 2 channels, any bit depth; decoded to 16-bit PCM. `LOOPSTART` comments set the start of the loop as in `.ogg` and `.opus`. |

A sound can be replaced with a file of another format: if `sound/barney/hello.wav` does not exist, the engine takes `hello.mp3`, `hello.ogg`, `hello.opus` or `hello.flac` instead. Maps, sound scripts and sentences keep the old name. The mouths of characters move with all formats: they follow the vowels of the recording. The console variable `s_mouth_open` sets how far they open, from 0 to 1 (0.4 by default).

The engine resamples decoded audio to its internal 44.1 kHz playback rate when necessary. Sound files are precached with the 2048-sound limit and mixed using the channel counts listed in [Engine Limits](./engine_limits.md#core-and-network-limits).

## Video

Video playback is implemented by the `func_screenmovie` entity and the engine's movie backend (`xash3d/engine/client/avi/`). Movie support requires FFmpeg: the engine can be built with `--enable-ffmpeg` or `--enable-ffmpeg-dlopen`; without `HAVE_FFMPEG`, `XASH_AVI` resolves to the null backend and video playback is disabled.

- Documented containers are `.avi`, `.mp4` and `.webm` (WebM with VP9 is recommended by the entity documentation for better compression; `.mp4` with H.264 is also used). Actual codec support is whatever the linked FFmpeg build provides.
- If no extension is supplied to the movie backend, `.avi` is appended by default (`COM_DefaultExtension`).
- Playback is rendered onto a brush face covered with the `MOVIE` texture; the entity exposes `Start On`, `Passable`, `Looped`, `Monochrome` and `Allow Sound` spawnflags.
- There is no hard file-duration or resolution limit in the engine, but the renderer limits simultaneous movies to 16 and unique video textures to 64 per level (`MAX_MOVIES`, `MAX_MOVIE_TEXTURES`). Keep resolutions reasonable for the target GPU.

## Materials, scripts and shaders

| File/path | Format and limits |
|-----------|-------------------|
| `scripts/materials.def` | Text file of physical material blocks. Each block has an impact decal, up to 16 impact particle names, 16 impact sounds and 16 step sounds (`MAX_MAT_SOUNDS`), volumes and step times; physical material names are 32-byte buffers. A built-in fallback is created when no `default` block exists. |
| `sound/materials.txt` | Half-Life list of textures with a material letter, used for textures without an entry in `*.mat`. No limit for the number of lines. |
| `features/materials.json` | Optional materials in the format of halflife-featureful, see [Working with Materials](./working_with_materials.md). |
| `scripts/*.mat` | Text files describing visual surface materials; all files are loaded and merged. Supports `material`, `smoothness`, `reflectScale`, `refractScale`, `aberrationScale`, `reliefScale`, `swayHeight`, `detailScale`, `detailmap`, `diffuseMap`, `normalMap`, `glossMap` and legacy `glossExp`. Material names and map paths are 64-byte buffers. See [Working with Materials](./working_with_materials.md) for values and channel layouts. |
| `gfx/decals/decalinfo.txt` | Text decal-group definitions consumed by the renderer. Each group can contain up to 512 entries (`MAX_GROUPENTRIES`); decal names are limited to 16 characters by the parser. Decal textures live in `gfx/decals/` and may use the `_norm`, `_gloss`/`_pbr`, `_hmap` suffixes. |
| `*.aur` | Aurora particle-system text scripts referenced by `env_particle` (`env_particle` also supports raw `.aur` paths in its particle-file property). Parsed by the renderer's Aurora particle system; textures are referenced by name. |
| Terrain files | `maps/<mapname>_heightmap.tga` (grayscale heightmap) and `maps/<mapname>_land.txt` (layer definitions). Up to 16 landscape texture layers (`MAX_LANDSCAPE_LAYERS`); see [Working with Materials](./working_with_materials.md). |
| Text resources | `titles.txt` (message table for `env_message`), `sound/sentences.txt` (sentence definitions for `scripted_sentence`/`ambient_generic`), and gameplay config files (`*.cfg`). These are plain-text engine/game resources. |
| GLSL shaders | Production shader sources in `game_dir/glsl/` (`.glsl` files with `.h` include fragments, including `hdr_probes.h` and `hdr_vertexlight.h`). The renderer compiles these at runtime; CPU-side constants and GPU shader files must stay in sync. Deploy updated GLSL together with any matching client/renderer change. |

## Not supported by the engine loaders

The following formats are **not** registered by the stock engine loaders and should be converted before use:

- Images: JPEG/JPG, PCX, GIF, WebP, TGA 16-bit/32-bit colormapped variants not listed above, interlaced (Adam7) PNG, compressed BMP and KTX2 files with supercompression or array/cubemap/3D layouts.
- Audio: FLAC, WMA, tracker modules, ADPCM or other compressed WAV encodings.
- Video: playback when the engine is built without FFmpeg; only formats/codecs supported by the linked FFmpeg build work.
- Maps/models/sprites: unsupported BSP versions other than v29, v30 and `QBSP2`; Studio models other than version 10; sprite versions other than 1, 2 and 32; alias models other than version 6.

For limits and format additions in the local implementation plans, see `plans/docs/hdr-lightmaps.md`, `plans/docs/hdr-probes.md` and `plans/docs/hdr-vertex-lighting.md`.
