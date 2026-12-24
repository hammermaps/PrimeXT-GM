---
sidebar_position: 13
---

# PBR Test Textures and Test Map

This page documents the PBR test texture pack, how it is converted to engine
textures, and how to use the `pbr_test` test map to check the PBR pipeline
step by step. See [Working with Textures](./working_with_textures.md) for the
general texture suffix and channel conventions and
[Working with Materials](./working_with_materials.md) for material parameters.

## Source pack and converted files

The source PNGs live in `textures/pbr_test/` and are AI-generated visual test
graphics (not physically calibrated, not seamless, and not pixel-aligned
between tiles). The converted engine textures are written directly into the
textures root as `textures/pbr_test*.dds` (uncompressed 32-bit BGRA with a full
mip chain):

| Converted file | Source | Purpose |
| --- | --- | --- |
| `textures/pbr_test.dds` | `base_color_albedo.png` | Base color / albedo |
| `textures/pbr_test_norm.dds` | `normal_tangent_space.png` | Tangent-space normal map |
| `textures/pbr_test_pbr.dds` | `roughness.png`, `metallic.png`, `ambient_occlusion.png`, `specular.png` | Packed PBR map |
| `textures/pbr_test_luma.dds` | `emissive.png` | Self-illumination (luma) |
| `textures/pbr_test_hmap.dds` | `height.png` | Height map for parallax mapping |
| `textures/pbr_test_disp.dds` | `displacement.png` | Displacement source copy; not loaded by the engine |

The packed map follows the documented layout: `R` = smoothness
(`1 - roughness`), `G` = metalness, `B` = ambient occlusion, `A` = specular
intensity.

Regenerate the DDS files from the source PNGs with:

```sh
/usr/bin/python3 scripts/convert_pbr_test_textures.py
```

Pass `--invert-normal-green` if bump lighting appears inverted (the pack's
normal map is AI-generated and its orientation cannot be derived from the
height map; PrimeXT expects DirectX-style normal maps).

### Channel encoding details

- The world shader samples the gloss/PBR map through `colormap2D()`, which
  decodes RGB with `ConvertSRGBToLinear()` while leaving alpha unchanged. The
  conversion script therefore stores the packed RGB channels sRGB-encoded so
  the shader receives the intended linear smoothness/metalness/AO values;
  alpha stores the linear specular intensity directly.
- `pbr_test_luma.dds` is added as raw texture RGB without an sRGB decode.
- The base color remains sRGB and is decoded by the shader.

## Test map

- Source map: `devkit/example_maps/pbr_test.map`
- Compiled map: `maps/pbr_test.bsp`
- Material: `scripts/pbr_test.mat` (`reliefScale 0.05`, `reflectScale 1.0`)

The map is a closed room whose walls, floor, ceiling and pillars use the
`pbr_test` material. It contains a static light, three `env_dynlight` lights
(white, warm, cool), an `env_cubemap` at room center (cubemaps are generated
automatically on map load), and was baked with `pxrad -hdr` so HDR lightmaps
are available for the PBR path. The material uses only `_pbr` (no `_gloss`
file), which exercises the `_gloss` -> `_pbr` -> `_spec` loader fallback for
BSP30 and PXWM world surfaces.

Run the map from the staged `mod/` directory:

```sh
cd mod && ./primext_run -game primext -log -dev 1 -windowed +map pbr_test
```

The texture name in the map is lowercase (`pbr_test`) because the map compile
tools use case-sensitive file lookups on Linux. To rebuild the BSP, place the
map source in `<gamedir>/maps/` next to a real `textures/` directory and run
`pxcsg`, `pxbsp`, `pxvis` and `pxrad -hdr`.

A PXWM variant of the same room is provided as `maps/pbr_test_pxwm.pxwm`. It
uses the two-step compile path (`pxcsg pbr_test_pxwm.map`, then
`pxbsp -format pxwm pbr_test_pxwm.map`, then `pxvis` and `pxrad -hdr`); the
direct `pxcsg -format pxwm` path produced incomplete surface geometry for this
map. The PXWM material loader now checks external `textures/<name>` files
before WAD textures, matching the BSP30 loader, so the same pbr_test material
and its `_norm`/`_pbr`/`_luma`/`_hmap` maps work in both formats:

```sh
cd mod && ./primext_run -game primext -log -dev 1 -windowed +map pbr_test_pxwm
```

Both variants were checked with the same console pose and cvars: base albedo +
luma, normal/gloss/parallax toggles, and PBR (`r_lighting_brdf 1`) render
consistently; PXWM with gloss is dark and without gloss noticeably brighter,
matching the BSP30 behavior described below.

## Step-by-step PBR checks

Use the console (or XRCON) to toggle one stage at a time:

1. **Base color and luma**
   ```text
   r_lighting_brdf 0
   gl_bump 0
   gl_specular 0
   gl_parallax 0
   ```
   Expect the albedo panel artwork with the orange indicator strips glowing
   via `_luma`. This verifies the base texture and emissive map.

2. **Normal map**
   ```text
   gl_bump 1
   ```
   Expect surface detail from the tangent-space normal map under the lights.
   If the lighting looks inverted, regenerate the normal map with
   `--invert-normal-green`.

3. **Packed gloss/PBR map, classic mode**
   ```text
   gl_specular 1
   r_lighting_brdf 0
   ```
   In classic mode the red channel of `pbr_test_pbr.dds` (smoothness) is used
   as specular intensity. This is not physically correct; it only confirms
   that the packed texture is bound and sampled.

4. **PBR lighting**
   ```text
   r_lighting_brdf 1
   ```
   Now the packed channels are used as smoothness, metalness, ambient
   occlusion and specular intensity. The test pack is strongly metallic and
   the room is closed and dark, so the panels look much darker than in classic
   mode: metals derive their brightness from reflections of the environment.
   Use the warm/cool dynamic lights and the auto-built cubemap to check
   highlights and reflection response. `gl_hdr 1` (default) together with the
   `-hdr` baked lightmaps is the intended path.

5. **Parallax / height map**
   ```text
   gl_parallax 1
   ```
   or
   ```text
   gl_parallax 2
   ```
   `gl_parallax 1` is simplified parallax offset mapping, `gl_parallax 2` is
   parallax occlusion mapping. The material's `reliefScale 0.05` controls the
   relief depth; view walls and floor at grazing angles to check the shift.

6. **Emissive map**
   `_luma` is always applied when present, independently of the PBR toggles;
   the orange strips should remain bright in every step above.

## Observed test results

Running the steps above from the map spawn point (central wall crop, mean
8-bit luminance) confirms that every map slot is active and decoded:

| Configuration | Mean luminance |
| --- | --- |
| Classic, base only (`brdf 0`, bump/spec/parallax off) | 48.2 |
| Classic + normal map (`gl_bump 1`) | 46.6 |
| Classic + normal + gloss (`gl_specular 1`) | 55.7 |
| PBR (`r_lighting_brdf 1`, all maps) | 17.9 |
| PBR without gloss map (`gl_specular 0`) | 26.6 |
| PBR with diagnostic packed map (metalness 0, AO 1) | 27.7 |
| Classic with diagnostic packed map (metalness 0, AO 1) | 52.9 |

Pixel differences between consecutive steps confirm that the normal map
(`gl_bump 1`), the packed gloss map (`gl_specular 1`) and the height map
(`gl_parallax 2`) all change the rendered surface; the packed map is not
being ignored.

The large PBR/classic difference has two expected causes:

- PBR applies the physical diffuse factor `albedo / M_PI` once in the shared
  shader path, while the classic path is a legacy direct multiply. This alone
  lowers the PBR result relative to classic; it matches the HDR lighting
  convention in `plans/docs/hdr-lightmaps.md`.
- The test pack is mostly metal (`metallic.png` averages about 0.85) and the
  closed room has a dark cubemap. Removing metalness and restoring AO 1 in a
  diagnostic packed map raises PBR luminance from 17.9 to 27.7 and classic
  from 55.7 to 52.9 (the remaining classic change comes from the changed
  smoothness/specular data). Metals derive their visible brightness from
  environment reflections, so they stay dark in this room by design.

No packed-channel decoding bug was found. The normal-map green orientation
could not be verified against the AI-generated height map; use
`--invert-normal-green` if bump lighting looks inverted.

## Known limitations

- The source maps are uncalibrated AI test graphics; use them to validate
  map slots, shader branches and channel decoding, not final material look.
- The packed RGB channels are sRGB-encoded specifically for the current
  `colormap2D()` decode path; re-check the values if that shader path changes.
- `pbr_test_disp.dds` is not consumed by the engine (no displacement or
  tessellation shader path).
- The PBR pipeline is still evolving; appearance may change as the lighting
  implementation is completed.
