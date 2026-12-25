---
sidebar_position: 10
description: Hard limits of the PrimeXT-GM engine, map compiler, renderer and game DLL, with the source definitions they come from.
---

# Engine Limits

This page collects the hard limits of the PrimeXT-GM engine, renderer, map compiler and game libraries. The values are taken from the current source tree and reflect the default engine build (`XASH_LOW_MEMORY=0`). Some values are overridden per game directory by `game_dir/gameinfo.txt`; those overrides are noted below. Hardware limits (for example the GPU maximum texture size) still apply on top of the engine limits.

For supported asset formats and their container layouts, see [Supported Formats](./supported_formats.md).

## Core and network limits

| Limit | Value | Source and notes |
|-------|-------|------------------|
| Connected clients | 32 | `MAX_CLIENTS = 1 << 5` (`xash3d/common/xash3d_types.h`); multiplayer `maxclients` is clamped to 4-32 |
| Runtime entity slots (edicts) | 32768 in PrimeXT | `max_edicts` in `game_dir/gameinfo.txt`; engine default is 1200 (`DEFAULT_MAX_EDICTS`), parser clamps to 64-32768 |
| Engine protocol edicts | 32768 | `MAX_EDICTS = 1 << 15`, protocol version 51 (`xash3d/engine/common/protocol.h`). Game messages send entity numbers as signed 16-bit values, which is why 32768 is the ceiling |
| Visible entities per frame | 2048 | `MAX_VISIBLE_PACKET = 1 << 11` (11 bits; Half-Life used 256) |
| Precached models | 16384 | `MAX_MODELS = 1 << 14`; every brush entity of a map uses one |
| Precached sounds | 2048 | `MAX_SOUNDS = 1 << 11` |
| Custom client files | 1024 | `MAX_CUSTOM = 1 << 10` |
| Engine events | 1024 | `MAX_EVENTS = 1 << 10` |
| Predictable weapons | 64 | `MAX_WEAPONS = 1 << 6` |
| User messages | 197 | `MAX_USER_MESSAGES`; engine reserves the remaining protocol message IDs |
| Light styles | 4096 | `MAX_LIGHTSTYLES`; BSP30 maps can only use styles 0-254 because a face stores them as bytes. Style 255 marks a free slot and is never assigned. The renderer supports 256 lightmaps (`MAX_LIGHTMAPS`) |
| Light styles per face | 4 | `MAXLIGHTMAPS` / `LM_STYLES`, for BSP30 and PXWM. If more styles reach a face, `pxrad` keeps the constant light and the strongest styles, and reports how many faces visibly lose light |
| Dynamic lights (engine protocol) | 32 dlights + 128 entity lights | `MAX_DLIGHTS`, `MAX_ELIGHTS`; renderer processes up to 96 dynamic lights per frame (`MAX_DLIGHTS` in `client/render/gl_local.h`) |
| Decals rendered per level | 4096 | `MAX_RENDER_DECALS` |
| Unique decal textures | 512 | `MAX_DECALS` (low-memory builds reduce this; see below) |
| Player decal image size | 768x768 | `PLDECAL_MAXWIDTH` / `PLDECAL_MAXHEIGHT` (`xash3d/engine/common/imagelib/imagelib.h`) |
| Effect pools (gameinfo) | temp ents 1024, beams 128, particles 65535 | `max_tempents`, `max_beams`, `max_particles` in `game_dir/gameinfo.txt`; see parsing bounds below |
| Engine temp-entity defaults (if omitted) | temp ents 500, beams 128, particles 4096 | `xash3d/filesystem/gameinfo.c`; parser clamps temp ents 300-2048, beams 64-512, particles 1024-131072 |
| Sound channels | 320 | `MAX_CHANNELS = 256 static + 64 dynamic` (`60 + NUM_AMBIENTS`, `NUM_AMBIENTS = 4`); `MAX_RAW_CHANNELS = 48`, `MAX_RAW_SAMPLES = 16384` (`xash3d/engine/client/sound.h`) |
| Packet fragmentation | min 508, default 1200, max 64000 bytes | `FRAGMENT_MIN_SIZE`, `FRAGMENT_DEFAULT_SIZE`, `FRAGMENT_MAX_SIZE` |

### String and entity limits

| Limit | Value | Source |
|-------|-------|--------|
| Resource path (`MAX_QPATH`) | 64 bytes | `xash3d/common/xash3d_types.h` |
| Entity key name (`MAX_KEY`) | 64 bytes | `xash3d/common/bspfile.h` |
| Entity key value (`MAX_VALUE`) | 4096 bytes | `xash3d/common/bspfile.h` |
| Map entity string (`MAX_MAP_ENTSTRING`) | 2 MiB | `xash3d/common/bspfile.h` |
| Server info string | 512 bytes | `MAX_SERVERINFO_STRING` |
| Userinfo string | 256 bytes | `MAX_INFO_STRING` |
| Console/script token | 2048 bytes | `MAX_TOKEN` |
| User message length | 2048 bytes | `MAX_USERMSG_LENGTH` |
| Print buffer | 8192 bytes | `MAX_PRINT_MSG` |

### Low-memory builds

When the engine is built with `--low-memory-mode 1` or `2` (`XASH_LOW_MEMORY`), `xash3d/engine/common/protocol.h` and `common.h` reduce several tables:

| Limit | Default (`0`) | Mode `1` | Mode `2` |
|-------|---------------|----------|----------|
| Visible packet | 2048 | 256 | 128 |
| Events | 1024 | 128 | 128 |
| Models | 16384 | 1024 | 512 |
| Sounds | 2048 | 2048 | 512 |
| Custom files | 1024 | 512 | 32 |
| Dynamic lights / entity lights | 32 / 128 | 32 / 128 | 16 / 32 |
| Render decals | 4096 | 128 | 64 |
| Static entities | 3096 | 128 | 32 |
| Unique decal textures | 512 | 512 | 256 |

GoldSrc compatibility clients use smaller legacy protocol field widths (for example 11-bit entity numbers and 10-bit model indices); the table above is for native Xash3D/PrimeXT clients and servers.

Protocol 50 is not compatible with older engine builds: client and server must be updated together, and game libraries built against the older `entity_state_t` (16-bit `skin`) have to be rebuilt. Beams saved by an older build lose their attached entities.

## Map and BSP limits

PrimeXT maps use the Half-Life BSP v30 layout with the XASH extra header v4 and the `PXED` extension container. Geometry is limited by the map compilers to ±32768 units per axis (`WORLD_MINS = -32768`, `WORLD_MAXS = 32768`, span 65536; `BOGUS_RANGE = WORLD_SIZE * 1.74 = 114032.64`) — `pxcsg` rejects geometry and entities outside that box. The engine reader also accepts Quake BSP v29 and the `QBSP2` variant; see [Supported Formats](./supported_formats.md#maps-and-bsp-containers).

Engine-side BSP constants (`xash3d/common/bspfile.h`, `XASH_ENGINE` view):

| Limit | Value |
|-------|-------|
| BSP header lumps / XASH extra lumps | 15 / 12 |
| Collision hulls (`MAX_MAP_HULLS`) | 4 |
| Embedded models (`MAX_MAP_MODELS`) | 2048 |
| Map entity string (`MAX_MAP_ENTSTRING`) | 2 MiB |
| Map entities constant (`MAX_MAP_ENTITIES`) | 8192 |
| Planes (`MAX_MAP_PLANES`) | 131072 |
| Nodes (`MAX_MAP_NODES`) | 262144 |
| Clipnodes (`MAX_MAP_CLIPNODES`) | 524288 (legacy HLBSP limit 32767; BSP2/BSP30EXT use 32-bit clipnodes) |
| Leafs (`MAX_MAP_LEAFS`) | 131072 |
| Vertexes (`MAX_MAP_VERTS`) | 524288 |
| Faces (`MAX_MAP_FACES`) | 262144 |
| Marksurfaces (`MAX_MAP_MARKSURFACES`) | 524288 |
| Texinfo (`MAX_MAP_TEXINFO`) | 262144 |
| Edges (`MAX_MAP_EDGES`) | 1048576 |
| Surfedges (`MAX_MAP_SURFEDGES`) | 2097152 |
| Internal textures (`MAX_MAP_TEXTURES`) | 2048 |
| Internal texture data (`MAX_MAP_MIPTEX`) | 32 MiB |
| Lighting lump (`MAX_MAP_LIGHTING`) | 32 MiB |
| Visibility data (`MAX_MAP_VISIBILITY`) | 16 MiB |
| Faceinfo (`MAX_MAP_FACEINFO`) | 8192 |
| Light styles per face (`MAXLIGHTMAPS` / `LM_STYLES`) | 4 |

The compilers check the BSP30 limits only when they write a `.bsp`. PXWM maps (`pxbsp -format pxwm`) use 32-bit indices through the whole pipeline and are not bound to the face, node, texinfo and texture counts above. These limits remain for PXWM: the ±32768 units world size, `max_edicts`, and 4063 switchable lights per map (styles 32-4095 without 255). BSP30 maps keep their limit of 32 switchable lights (styles 32-63); `pxcsg` and `pxbsp` stop with an error above it.

The engine enforces structural limits while loading (for example the clipnode limits, leaf data buffer and lighting/visibility sizes). Several `MAX_MAP_*` constants are also used for `mapstats` reporting, and the XASH extra lumps listed in `bspfile.h` are limited by the 32-bit lump lengths in the file format.

Runtime entity slots are still bounded by the game's `max_edicts` setting (32768 in PrimeXT), regardless of the engine map constants.

Beams and entity lights pack the entity number (16 bits) and the attachment (4 bits) into one 32-bit value, see `BEAMENT_INDEX` in `xash3d/engine/customentity.h`. Temp entity messages (`TE_BEAMENTS`, `TE_BEAMENTPOINT`, `TE_BEAMRING`, `TE_BEAMFOLLOW`, `TE_ELIGHT`) write it with `WRITE_LONG`; `TE_KILLBEAM` still takes a short.

PXWM maps have no BSP leaf PVS; the game filters entities and surfaces by the visibility cells of the map instead.

## Models and sprites

### Studio models (`.mdl`)

The engine Studio model loader expects `IDST` version 10 with `IDSQ` sequence groups. Compile-time limits from `xash3d/engine/studio.h` (`XASH_ENGINE` view):

| Limit | Value |
|-------|-------|
| Vertices per submodel (`MAXSTUDIOVERTS`) | 16384 |
| Total animation sequences (`MAXSTUDIOSEQUENCES`) | 256 |
| Textures / skins (`MAXSTUDIOSKINS`) | 256 |
| Source-movement bones (`MAXSTUDIOSRCBONES`) | 512 |
| Bones actually used (`MAXSTUDIOBONES`) | 128 |
| Submodels per model (`MAXSTUDIOMODELS`) | 32 (engine header; PrimeXT SDK headers define 256; HDR `HVLT` vertex-light records cover 32 submodels per model) |
| Body parts per submodel (`MAXSTUDIOBODYPARTS`) | 32 |
| Sequence groups (`MAXSTUDIOGROUPS`) | 16 |
| Textures per model (`MAXSTUDIOMESHES`) | 256 |
| Bone controllers (`MAXSTUDIOCONTROLLERS`) | 32 |
| Attachments (`MAXSTUDIOATTACHMENTS`) | 64 |
| Bone weights per vertex (`MAXSTUDIOBONEWEIGHTS`) | 4 |
| Pose parameters (`MAXSTUDIOPOSEPARAM`) | 24 |
| Name length (`MAXSTUDIONAME`) | 32 |
| Studio lightmap size (`MAX_STUDIO_LIGHTMAP_SIZE`) | 256 |

Hardware skinning uses the GPU vertex uniform budget: the renderer computes a bone limit from `GL_MAX_VERTEX_UNIFORM_COMPONENTS_ARB` (reserving 22 uniforms, 7 per bone), clamps it to `MAXSTUDIOBONES` (128), refuses to initialize below 32 bones and warns when the limit is below 128 (`client/render/gl_export.cpp`).

### Sprites (`.spr`)

Sprites use the `IDSP` header. Versions 1 (Quake), 2 (Half-Life) and 32 (Xash3D extended 32-bit) are supported (`xash3d/engine/sprite.h`, `mod_sprite.c`). Frame types are single frames, frame groups and Xash3D angled groups (`FRAME_ANGLED`, indexed 0-7). There is no fixed frame-count constant; every frame and group is validated against the file length on load.

Half-Life version 2 headers store a float bounding radius and a float beam length (`dsprite_hl_t` in `xash3d/engine/sprite.h`); the loader converts the radius to the integer engine radius and treats `beamlength` as the standard field. Older Xash3D files that encoded `facetype` (only `SPR_CULL_NONE` differs from the default) as integer `1` in that field are detected by raw bit pattern so existing face-culling assets keep working; all other bit patterns are standard float beam lengths. HLAM's sprite editor reads and writes this standard layout and preserves real GoldSrc files byte-for-byte on roundtrip.

### Packages (PAK / PXPK)

Standard Quake/GoldSrc PAK directories use 64-byte entries and are loaded up to `MAX_FILES_IN_PACK` (65536 entries). PrimeXT `PXPK` version 1 archives are additionally loaded by the engine (`xash3d/filesystem/pxpak.c`, `SEARCHPATH_PXPAK`): up to 1,048,576 entries, path names up to 4096 bytes, 64-bit offsets/stored/uncompressed sizes, stored or zlib-compressed entries, and per-entry CRC32 verification. The engine serves compressed entries through `file_t` zlib streaming (`Open`/`Read`/`Seek`) and decompresses full files for `FS_LoadFile`; a malformed header, directory CRC, entry CRC, compression method or bounds check rejects the archive. `.pak` and `.pxpak` share archive search-path precedence with `.pk3` and loose files; the actual override order is the `g_archives` order in `xash3d/filesystem/searchpath.c` (`pak` → `pxpak` → `pk3`/`pk3dir` → `wad`). HLAM's package editor supports both formats; PXPK entries carry an asset-type hint for shaders, normal maps, textures, models, sprites, maps, sounds, scripts, text and binary files.

### Quake alias models

Legacy Quake alias models (`IDPO` version 6, `xash3d/engine/alias.h`) are accepted by the engine's model loader for compatibility; new content should use Studio models.

## Renderer and lighting limits

PrimeXT's GL renderer defines these capacities (`client/render/gl_local.h`, `gl_world_new.cpp`, `gl_decals.cpp`, `gl_rpart.h`, `gl_shader.h`, `gl_studio.h`):

| Limit | Value |
|-------|-------|
| Visible entities per frame (`MAX_VISIBLE_ENTS`) | 4096 |
| Sorted BSP faces (`MAX_SORTED_FACES`) | 32768 |
| Subview faces (`MAX_SUBVIEW_FACES`) / occluded faces (`MAX_OCCLUDED_FACES`) | 1024 / 1024 |
| Sorted studio meshes (`MAX_SORTED_MESHES`) | 2048 |
| Movies / video textures per level | 16 / 64 |
| Light styles / lightmaps | 4096 / 256 |
| Dynamic lights per frame (renderer) | 64 |
| Instanced vertex-light cache entries (`MAX_LIGHTCACHE`) | 8196 |
| Subview textures / framebuffers | 64 / 64 |
| Color attachments per FBO | 8 |
| Ref pass stack (`MAX_REF_STACK`) | 8 |
| GLSL programs (`MAX_GLSL_PROGRAMS`) | 4096 |
| Shader option string (`MAX_OPTIONS_LENGTH`) | 512 bytes |
| Quake particles (`MAX_PARTICLES`) | 8192 |
| Brush decals per level (`MAX_BRUSH_DECALS`) | 4096 |
| Decal group entries (`MAX_GROUPENTRIES`) | 512 per group |
| Decal fragment vertices / indices | 32 / 96 |
| Terrain layers (`MAX_LANDSCAPE_LAYERS`) | 16 |

Generic image dimensions are capped at 8192x8192 by the engine image loader (`IMAGE_MAXWIDTH` / `IMAGE_MAXHEIGHT` in `xash3d/engine/common/imagelib/imagelib.h`) and by the driver's `GL_MAX_TEXTURE_SIZE`; DDS files are additionally limited to 16 mip levels (`DDS_MAX_MIPS`). See [Supported Formats](./supported_formats.md#images-and-textures) for per-format restrictions.

### HDR extension limits (`PXED`)

`pxrad -hdr` stores linear lighting in the `PXED` extension container (XASH extra lump 6). The container and chunk readers enforce:

| Structure | Limits |
|-----------|--------|
| `PXED` container v1 | 24-byte header, 24-byte directory entries, 4-byte alignment, unknown chunks skipped by readers and preserved by writers; serialized size must fit a signed 32-bit offset (2 GiB minus 1) |
| `HLMP` v1/v2 lightmaps | 4 styles per face, 24-byte face entry, 6-byte RGB16F sample; stored half-float range 0-65504, writer scales by 0.25 (decode scale 4) for an effective range up to 262016; v1 is the legacy 24-byte header, v2 uses the 28-byte header with decode scale |
| `HPRB` v1 probes | 80-byte header; visibility map 16x16 (256 floats per probe); max depth 16, max 131072 probes, max 262144 nodes; probe spacing bounds 1-65536 (CLI minimum 4, default 32); runtime lookup considers probes within 1024 units of the camera; storage is 36-byte node, 28-byte probe, 112-byte style and 1024-byte visibility per probe |
| `HVLT` v1 vertex lighting | 24-byte header, 272-byte model entry, 32 MDL submodel offset pairs per model, 4 style records per vertex (RGB irradiance + XYZ direction as FP32) |

Malformed or unsupported HDR chunks are rejected and the renderer keeps using the LDR lighting path.

## Game DLL and material limits

| Limit | Value | Source |
|-------|-------|--------|
| Predictable weapons (`MAX_WEAPONS`) | 64 | `game_shared/cdll_dll.h` (weapon bit array is 8 bytes) |
| HUD weapon slots / item types / item types enum | 5 / 6 / 5 | `MAX_WEAPON_SLOTS`, `MAX_ITEM_TYPES`, `MAX_ITEMS` |
| Ammo types and slots | 32 each | `MAX_AMMO_TYPES`, `MAX_AMMO_SLOTS` |
| Teams / team name length | 32 / 16 bytes | `server/gamerules/teamplay_gamerules.h` |
| AI graph nodes / initial visible links | 1024 / 128 | `server/nodes.cpp` |
| Physical material sound/part lists | 16 entries each | `MAX_MAT_SOUNDS` (`game_shared/material.h`) |
| Physical / visual material name buffers | 32 / 64 bytes | `matdef_t::name`, `matdesc_t::name` |
| Landscape texture layers | 16 | `MAX_LANDSCAPE_LAYERS` |

Map scripts (`.mat`, `materials.def`, `.aur`, `decalinfo.txt`) are described in [Supported Formats](./supported_formats.md#materials-scripts-and-shaders).

## Where the limits come from

- `xash3d/engine/common/protocol.h` — protocol field widths and network resource limits
- `xash3d/engine/common/common.h`, `xash3d/engine/client/sound.h` — decals, strings and sound channels
- `xash3d/common/bspfile.h`, `xash3d/engine/common/mod_bmodel.c`, `mod_studio.c`, `mod_sprite.c` — BSP, Studio and sprite formats
- `xash3d/engine/common/imagelib/` — image decoders and size caps
- `xash3d/engine/studio.h`, `sprite.h`, `alias.h` — model format constants
- `xash3d/engine/common/hdr_probe_field.h`, `xash3d/common/bsp_extdata.h`, `hdr_vertexlight.h` — HDR storage limits
- `game_dir/gameinfo.txt`, `xash3d/filesystem/gameinfo.c` — per-game entity/effect pool settings
- `client/render/gl_local.h`, `gl_export.cpp`, `gl_decals.cpp`, `gl_world_new.cpp`, `gl_studio.h`, `gl_shader.h`, `gl_rpart.h` — renderer limits
- `game_shared/cdll_dll.h`, `game_shared/material.h`, `server/gamerules/teamplay_gamerules.h`, `server/nodes.cpp` — game DLL limits
