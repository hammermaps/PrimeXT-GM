---
sidebar_position: 12
description: Helper scripts and recommended external tools for converting and validating PrimeXT assets such as DDS textures, audio, video, WADs and models.
---

# Asset Tools

This page covers the tools and conversion helpers for preparing content in the formats accepted by PrimeXT. For the format list and container restrictions see [Supported Formats](./supported_formats.md); for hard numeric limits see [Engine Limits](./engine_limits.md).

The repository ships small cross-platform helpers in `scripts/asset_tools/` for the most common conversions. They are optional wrappers around well-known open-source tools and never replace the image editor for authoring; use them for batch conversion, mipmap generation and validation.

## Helper scripts

Run these scripts from the repository root with Python 3.9+:

| Script | Purpose | Requirements |
|--------|---------|--------------|
| `scripts/asset_tools/convert_textures.py` | PNG/TGA/BMP/JPG/WebP/TIFF → DDS (DXT1, DXT3, DXT5, BC5) with full mip chain | Python 3.9+ and Pillow with compressed DDS writing (tested with Pillow 13.0) |
| `scripts/asset_tools/convert_audio.py` | Any ffmpeg-readable audio → WAV (PCM 8/16-bit), MP3 (ID3v2.4), Ogg Vorbis, Opus | `ffmpeg` in `PATH`; `ffprobe` recommended for channel detection |
| `scripts/asset_tools/convert_video.py` | Any ffmpeg-readable video → WebM (VP9/Opus), MP4 (H.264/AAC), AVI (MPEG-4/MP3) | `ffmpeg` in `PATH` |
| `scripts/asset_tools/check_assets.py` | Scans asset files and validates extensions, headers, dimensions, channels and limits | Python 3.9+; `ffprobe` optional (audio/video probing) |
| `scripts/asset_tools/make_foliage_models.py` | Generates the example plants for [Vegetation](./vegetation.md) | Pillow and the devkit (`--tools <devkit>`) |

For maps and models there are two tools of their own: [pxterrain](./tools/pxterrain.md) generates landscapes, skies and textures, [pxmap2mdl](./tools/pxmap2mdl.md) makes walkable models from the brushes of a map.

Install the Python dependency and verify ffmpeg:

```sh
python3 -m pip install pillow
ffmpeg -version
ffprobe -version
```

`convert_textures.py` needs a Pillow build that can write compressed DDS (DXT/BC5). Pillow 13.0 is tested; if the script prints `this Pillow build lacks compressed DDS writing`, upgrade Pillow. The audio and video scripts require ffmpeg builds that include `libmp3lame`, `libvorbis`, `libopus`, `libvpx-vp9` and `libx264`; check with `ffmpeg -encoders` if a conversion fails with an encoder error.

### Converting RMF maps

`rmf2map.py` converts a Worldcraft/Hammer 3.x `.rmf` file (version 1.8 or 2.2) to a Valve 220 `.map` for `pxcsg`:

```sh
python3 scripts/asset_tools/rmf2map.py c1a0.rmf c1a0.map
```

### Building large test worlds from Half-Life maps

Half-Life maps are good tests for the cell based [PXWM](./supported_formats.md#building-and-converting-pxwm-maps) worlds. They belong to Valve: use them only if you own the game, and do not commit or redistribute the sources, the textures or the compiled results.

| Source | Contents |
|--------|----------|
| Half-Life SDK | A few original `.rmf` files, convert them with `rmf2map.py` |
| [Complete Half-Life map sources (ModDB)](https://www.moddb.com/addons/complete-half-life-map-sources) | `.map`, `.rmf` and `.jmf` files of most chapters |
| [Half-Life Unified SDK Map Decompiler](https://developer.valvesoftware.com/wiki/Half-Life_Unified_SDK_Map_Decompiler) | Creates a `.map` from the `.bsp` files of the game, for the maps without a source |

`join_maps.py` joins maps at their level changes. `trigger_changelevel` names the next map and an `info_landmark` which marks the same place in both maps, so the maps can be aligned exactly. Both maps contain a copy of the passage and close it behind the trigger; the script removes what stands in the open space of the neighbour. It needs a compiled BSP30 file of every map without leaks to know this space:

```sh
pxcsg -noclip c1a0 && pxbsp -noclip c1a0      # for every map
python3 scripts/asset_tools/join_maps.py --bsp maps/ -o joined/ c1a0.map c1a0d.map c1a0a.map c1a0b.map
```

- Many maps occupy the same space as a map further along the story, Half-Life never loads them together. Such a map starts a new group and every group becomes one `.map` file.
- Level changes and `info_texlights` entities are left out of joined maps. Names get the map name as prefix.
- Logic that runs at map start (`trigger_auto`, intro sequences) starts for all maps of the group at once.

`merge_maps.py` places maps or joined groups in one world, side by side or, if that needs too much space, interlocked:

```sh
python3 scripts/asset_tools/merge_maps.py -o world.map --static --dynlights 2 --shell-only none joined/*.map
```

- `--dynlights N` turns up to N lights of every map into `env_dynlight`.
- `--static` turns doors and other opaque brush entities into world geometry. Very large worlds need it, the game has 32768 entity slots (`max_edicts` in `gameinfo.txt`).
- `--interactive` works like `--static`, but keeps doors, buttons, chargers, trains, moving platforms, their trigger logic (`multi_manager`, `trigger_*`, `path_*` and similar), effects, ambient sounds, decals and switchable lights. Other entities with a `targetname`, such as sprites or breakables, stay as well. Monsters, their scripts and AI nodes are removed. All of Half-Life together then uses about 13,800 entity slots. Keeping every entity (`--all-entities`) is only possible for a few maps: all of Half-Life together needs about 23,700 entity slots of the 32768 the engine allows.
- `--shell-only MAPS` puts a closed shell only around the listed maps. Use it for maps that leak. Without the option every map gets a shell.

`join_maps.py` drops entities that exist in both maps of a transition. References to a dropped copy are redirected to the one that stays, and names that only one other map of the group uses are linked across the old map border.

Build the result with `pxcsg -format pxwm`, it exceeds the BSP30 limits quickly:

```sh
pxcsg -format pxwm world && pxbsp world && pxvis -fast world && pxrad world
```

`merge_maps.py` writes `"_format" "pxwm"` into the worldspawn of the result, so the option can also be left out. Check the finished map in the game with [`entity_check`](./debugging_utils.md#entity-tools).

### Texture lights of the Half-Life textures

`game_dir/devkit/lights.rad` (staged as `mod/sdk/lights.rad`) lists the lamp textures of Half-Life with color and brightness. `pxrad` reads `lights.rad` from the directory it is started in, and `maps/<map>.rad` for a single map:

```sh
cp game_dir/devkit/lights.rad mod/primext/maps/
```

The colors are measured from the lightmaps on the lamps of the original maps, the brightness is adjusted until the light around the lamps matches the original. `info_texlights` entities in a map replace the values of the list. Many of the published sources contain such an entity with values for other compilers, remove it to use the list.

### Extracting WAD textures for upscaling

`extract_wad.py` writes the textures of WAD3 files as PNG and adds a wrapped border, so an upscaler keeps them tileable. After upscaling, `--finish` removes the border and writes `.tga` files with first versions of the normal and gloss maps for the `textures/` folder of the mod, see [Working with textures](./working_with_textures.md):

```sh
python3 scripts/asset_tools/extract_wad.py -o work halflife.wad xeno.wad liquids.wad
# upscale work/upscale_in/ to work/upscale_out/ with a tool of your choice
python3 scripts/asset_tools/extract_wad.py -o work --finish
```

### External authoring tools

For features the bundled scripts do not encode, use one of the standard DDS tools:

- [NVIDIA Texture Tools Exporter](https://developer.nvidia.com/nvidia-texture-tools-exporter) (standalone or Photoshop plugin, includes `texconv` CLI): best quality **BC7** and **BC6H** export, BC4/BC5 and mip map generation.
- [Paint.NET](https://paintnet.ru/download/): convenient editor for BC1/BC3/BC5/BC7 DDS textures.
- [Photoshop DDS plugin](/binary/dds.8bi): BC1/BC3/BC5 DDS export; use the box filter when generating mip maps.
- `pxmakewad` from the PrimeXT SDK (`mod/sdk/pxmakewad` after staging): creates or edits WAD3 texture archives.
- `pxstudiomdl` from the SDK: compiles Studio models and embeds TGA, BMP, PNG or DDS textures; see [pxstudiomdl](./tools/pxstudiomdl.md).
- HLAM (`mod/sdk/hlam` after staging): browses and edits PrimeXT/Xash3D Studio models, WAD3 texture archives and Half-Life Sprite v2 (`.spr`) files, including sprite image-sequence import and export with `sprite.meta` metadata. It also opens, extracts, edits and creates Quake/GoldSrc PAK archives and PrimeXT extended PXPK packages (zlib compression, CRC32, shader/normal-map/texture/binary entries).

## Textures: converting to DDS

`convert_textures.py` reads common image formats (including sources the engine cannot load directly, such as JPG/WebP) and writes DDS textures the engine accepts, including mip maps.

### Supported output formats

| `--format` | Encoding | Use for | Notes |
|------------|----------|---------|-------|
| `dxt1` | BC1, 4 bpp | Opaque base color/detail textures | Alpha channel is discarded |
| `dxt3` | BC2, 8 bpp | Explicit 4-bit alpha (hard cutouts) | Sharp alpha steps |
| `dxt5` | BC3, 8 bpp | Base textures with smooth alpha | 8 bpp |
| `bc5` | ATI2/BC5, 8 bpp | Normal maps (`_norm`) and height maps (`_hmap`) | Stores R/G only; converted to RGB source, alpha discarded; written as DX10 `BC5_TYPELESS` which the engine maps to `PF_ATI2` |
| `auto` | Rule-based | Batch directories | `_norm`/`_hmap` → `bc5`; image with alpha < 255 → `dxt5`; otherwise `dxt1` |

BC4, BC6H and BC7 are not encoded by the bundled script because Pillow does not expose those encoders. Use NVIDIA Texture Tools Exporter/paint.net/Photoshop for them; see the recommendations below.

The converter generates a full mip chain from the top level down to 1×1 by default (the engine reads at most `DDS_MAX_MIPS = 16` levels). Keep mip maps enabled; textures without mips produce visible shimmering in game. `--no-mips` exists only for debugging or special cases.

### Usage examples

```sh
# Convert one base texture into a DDS next to the source
python3 scripts/asset_tools/convert_textures.py wall1.png

# Convert into a textures/ directory (single file output path also works)
python3 scripts/asset_tools/convert_textures.py wall1.png -o textures/wall1.dds

# Normal map from an OpenGL-style source: encode BC5 and invert green for DirectX
python3 scripts/asset_tools/convert_textures.py wall1_norm.png --format bc5 --flip-green -o textures/

# Batch convert a directory tree; existing output files are skipped unless --force
python3 scripts/asset_tools/convert_textures.py source_textures/ -o textures/ --recursive

# Override the automatic format for all files
python3 scripts/asset_tools/convert_textures.py source_textures/ -o textures/ --recursive --format dxt5 --force
```

Options:

- `--format auto|dxt1|dxt3|dxt5|bc5` — target compression (default `auto`).
- `--flip-green` — invert the green channel, for converting OpenGL-style normal maps to the DirectX-style maps PrimeXT expects. It also affects ordinary color textures if applied to them, so only use it on normal maps.
- `--max-size N` — downscale images whose width or height exceeds N (default and maximum 8192, matching the engine image cap).
- `--no-mips` — do not generate mip maps (not recommended).
- `--recursive` — recurse into input directories; `--force` — overwrite existing `.dds` files.
- `-o/--output` — output directory; for one input file a `.dds` path is accepted too. Without `-o`, output is written next to the source with `.dds`.

### Recommended compression per texture type

PrimeXT's texture suffixes are described in [Working with Textures](./working_with_textures.md) and [Working with Materials](./working_with_materials.md).

| Texture | Suffix | Recommended DDS format | Bundled script |
|---------|--------|------------------------|----------------|
| Base color, opaque | none | BC7 for best quality; BC1 (DXT1) for size | `auto`/`dxt1` |
| Base color with alpha | none | BC7; BC3 (DXT5) if BC7 is unavailable | `auto`/`dxt5` |
| Normal map | `_norm` | BC5 | `auto`/`bc5` |
| Height map | `_hmap` | BC4 or BC5 | `auto`/`bc5` |
| Gloss/ORM/PBR mask | `_gloss` or `_pbr` | BC7 (channel precision matters; BC3 is a fallback) | `dxt5` |
| Self-illumination, LDR | `_luma` | BC7 | `dxt5`/`dxt1` |
| Self-illumination, HDR | `_luma` | BC6H (`BC6H_UF16`, or `BC6H_SF16`) with values above 1.0 in the source | external tool only |
| Detail texture | `_detail` | BC7 or BC1 | `auto`/`dxt1` |

Additional guidance:

- Keep the original PNG/TGA source files; DDS compression is lossy. Keep textures in sRGB; PrimeXT converts in the shader, so do not premultiply gamma in an editor.
- Use power-of-two dimensions (256, 512, 1024, 2048, 4096, 8192). The script warns about non-power-of-two textures; they load but can cause mip/UV problems.
- Engine texture names are case-insensitive; keep the base name and suffix exactly matching the existing model/WAD texture name.
- Brush/WAD textures should stay at 256×256 or below, otherwise UV mapping can shift when the WAD texture is replaced by an external texture.
- For HDR skyboxes, export six faces as DDS BC6H (or TGA for LDR) into `gfx/env/`; for HDR `_luma` maps use BC6H with a real HDR/float source (EXR/HDR). The engine accepts BC6H textures and decodes them as FP16; see [Supported Formats](./supported_formats.md#images-and-textures).
- **WAD packaging:** use `pxmakewad` for WAD3 archives. It reads TGA, BMP, PNG, DDS, MIP and LMP source images and writes WAD3. Example: `pxmakewad "C:/images/*.bmp" "new.wad" -defaults`. Useful options (from `pxmakewad` help): `-replace`, `-forcereplace`, `-resize <percent>`, `-alphathres <0-1>`, `-defaults`, `-outputfmt bmp|dds|png|tga`, `-dev <1-5>`.
- **Models:** `pxstudiomdl` embeds TGA, BMP, PNG or DDS textures; external high-resolution model textures are placed in `textures/<model>/<texture>[_suffix].dds`. See [Working with Textures](./working_with_textures.md) and [pxstudiomdl](./tools/pxstudiomdl.md).

## Audio: converting sound assets

`convert_audio.py` wraps ffmpeg and sets the container/codec options the engine expects:

| `--format` | Codec and container | Notes |
|------------|---------------------|-------|
| `wav` | PCM 16-bit (`pcm_s16le`) or 8-bit (`pcm_u8` with `--bit-depth 8`) | Use for short effects or when exact loop markers are needed; mono/stereo only |
| `mp3` | `libmp3lame`, ID3v2.4 (`-id3v2_version 4 -write_id3v1 0`) | Engine does not support ID3v1; the script avoids writing it and removes ID3v1 tags |
| `ogg` | `libvorbis`, default quality 6 (`--ogg-quality`) or `--bitrate` | Mono/stereo |
| `opus` | `libopus`, default 128 kbps (`--bitrate`) | Mono/stereo; Opus is always 48 kHz internally, the engine resamples as needed |
| `flac` | `flac`, 16 bit | Mono/stereo, without loss, about half the size of WAV |

```sh
# Convert one file to Ogg Vorbis
python3 scripts/asset_tools/convert_audio.py sound/beep.wav -o sound/beep.ogg --format ogg

# Batch encode music to Opus
python3 scripts/asset_tools/convert_audio.py music_src/ -o sound/music/ --format opus --recursive --bitrate 128k

# Downmix a surround recording to stereo and keep a WAV master
python3 scripts/asset_tools/convert_audio.py master_5_1.wav -o sound/ambience/ --format wav --channels 2
```

Options: `--channels auto|1|2` (auto keeps mono/stereo and downmixes more than two channels), `--ogg-quality 0-10`, `--bitrate`, `--bit-depth 8|16` (WAV), `--recursive`, `--force`, `-o/--output`. The script skips existing outputs unless `--force`.

Notes:

- The engine supports only mono/stereo playback; multi-channel masters are downmixed to stereo by the script.
- MP3 files must use ID3v2.4. The script sets this explicitly and disables ID3v1; if you convert elsewhere, keep ID3v2.4 or strip tags.
- Keep loop/synchronisation markers if your sound relies on them: converting through ffmpeg may drop cue metadata; retain a WAV source where cue points are required.
- Sound paths are found in `sound/` under the game directory; sound entries are precached at level load (2048 sound precache limit).

## Video: converting movies

`convert_video.py` produces the containers documented for [func_screenmovie](./entities/func_screenmovie.md), always with even dimensions (`pad=ceil(iw/2)*2:ceil(ih/2)*2`) and `yuv420p` pixel format:

| `--format` | Video codec | Audio codec | Notes |
|------------|-------------|-------------|-------|
| `webm` | VP9 (`libvpx-vp9`, CRF 32 default) | Opus (`libopus`, 128k) | Recommended: smaller files for the same quality |
| `mp4` | H.264 (`libx264`, CRF 20 default) | AAC (`aac`, 128k) | Broad compatibility |
| `avi` | MPEG-4 Part 2 (`mpeg4`, qscale 5) | MP3 (`libmp3lame`, 192k) | Legacy fallback |

```sh
# Recommended WebM conversion
python3 scripts/asset_tools/convert_video.py intro.mp4 -o media/ --format webm

# H.264 MP4, strip audio
python3 scripts/asset_tools/convert_video.py clips/ -o media/mp4/ --format mp4 --recursive --no-audio

# Legacy AVI with audio
python3 scripts/asset_tools/convert_video.py intro.mkv -o media/intro.avi --format avi
```

Options: `--crf 0-63` (quality for webm/mp4; lower is better), `--preset` for x264 (default `medium`), `--avi-quality 1-31` (default 5), `--audio-bitrate` (default 128k for Opus/AAC), `--no-audio`, `--recursive`, `--force`, `-o/--output`.

Notes:

- When no extension is passed to the movie backend, `.avi` is appended by default; keep the correct extension in the filename and reference that name on `func_screenmovie`.
- There is no hard engine duration/resolution limit; the renderer limits simultaneous movies to 16 and unique video textures to 64 per level. Keep resolution reasonable for the target GPU.
- Video playback requires an engine build with FFmpeg (`--enable-ffmpeg` or `--enable-ffmpeg-dlopen`); without it video playback is disabled. The actual codec set depends on the linked FFmpeg build.
- Send audio-bearing movies through `--format webm` or `mp4` if you want smaller downloads; AVI is retained for compatibility with older content.

## Validating assets

`check_assets.py` scans files and reports errors (things the documented engine loaders reject) and warnings (non-fatal recommendations such as missing DDS mipmaps or a DXT normal map):

```sh
# Scan the shipped game directory
python3 scripts/asset_tools/check_assets.py game_dir

# Scan your staged mod and fail on warnings too
python3 scripts/asset_tools/check_assets.py mod/primext --strict

# Check one directory tree
python3 scripts/asset_tools/check_assets.py path/to/textures path/to/sound
```

What it checks:

- **Images/DDS:** magic/signature and header validation for DDS, TGA, PNG, BMP and KTX2; dimensions against `--max-size` (default 8192); PNG interlace/bit-depth rules; TGA image types and bit depths; BMP DIB headers and compression; DDS FourCC/DX10 format support, mip count (≤ 16) and missing-mip warnings; suffix hints for `_norm` (BC5/BC7) and `_luma` (BC6H).
- **Models/WAD:** `IDST` Studio version 10, `IDSP` sprite versions 1/2/32, and `WAD3` magic.
- **Audio:** WAV RIFF format tag/bit depth (PCM 8/16-bit or MP3 tag 85), mono/stereo channel limit, MP3 ID3v1 rejection and ID3v2.4 warning; ffprobe verification of Ogg/Vorbis, Opus and MP3 codec/channel layout.
- **Video:** ffprobe readability for documented containers; warning for other containers (convert to `.webm`/`.mp4`/`.avi`).
- **Unsupported media:** errors for image/audio extensions not handled by the engine loaders (for example `.jpg`, `.webp`, `.flac`, `.wma`) with a pointer to convert them.

Exit status is `0` when no errors were found; `1` if errors exist, or if warnings exist with `--strict`. The checker reads file headers, not full engine validation; always verify converted assets in-game, especially DDS compression quality and mip artifacts.

## Quick troubleshooting

- **Script reports missing Pillow / compressed DDS unsupported:** install or upgrade Pillow: `python3 -m pip install -U pillow` (tested with 13.0).
- **ffmpeg missing or encoder not found:** install ffmpeg with libmp3lame, libvorbis, libopus, libvpx and x264. `ffmpeg -encoders | grep -E "mp3|vorbis|opus|vp9|x264"` shows what your build has.
- **Need BC7 or BC6H:** use NVIDIA Texture Tools Exporter (or Paint.NET/Photoshop DDS plugin). The bundled texture converter intentionally stops at DXT1/DXT3/DXT5/BC5 because Pillow has no BC7/BC6H encoder.
- **Texture rejected or looks blocky:** check the suffix mapping (`_norm` = BC5), enable mip maps, keep power-of-two dimensions and verify compression artifacts in-game. BC1/DXT1 discards alpha.
- **Normal map looks inverted:** ensure the source is DirectX-style; use `--flip-green` when converting an OpenGL-style normal map.
- **MP3 warning about ID3v1/ID3v2.3:** reconvert with `convert_audio.py --format mp3` (writes ID3v2.4 and disables ID3v1).
- **Video does not play:** ensure the engine was built with FFmpeg, use `.webm`/`.mp4`/`.avi`, and check that the movie filename extension is passed to `func_screenmovie`.

See also: [Supported Formats](./supported_formats.md), [Engine Limits](./engine_limits.md), [Working with Textures](./working_with_textures.md), [Working with Materials](./working_with_materials.md), [func_screenmovie](./entities/func_screenmovie.md) and [pxstudiomdl](./tools/pxstudiomdl.md).
