PBR TEST TEXTURE SET
====================

Source graphics
---------------
Nine 512x512 PNG maps extracted from one AI-generated reference sheet:
- base_color_albedo.png      base color / albedo (sRGB)
- normal_tangent_space.png   tangent-space normal map
- roughness.png              roughness (grayscale; smoothness = 1 - roughness)
- metallic.png               metalness (grayscale)
- ambient_occlusion.png      ambient occlusion (grayscale)
- height.png                 height map for parallax mapping
- emissive.png               self-illumination / luma
- specular.png               specular intensity
- displacement.png           displacement source (not loaded by the engine)

These are visual test graphics, not physically calibrated production maps;
map values and pixel correspondence between tiles are approximate and the set
is not seamless. They verify map slots, shader branches, channel decoding and
visible response; use authored/calibrated maps for final material validation.

Converted engine textures (textures/pbr_test*.dds, uncompressed 32-bit BGRA,
full mip chain)
- textures/pbr_test.dds        base color / albedo
- textures/pbr_test_norm.dds   tangent-space normal map (DirectX-style slots)
- textures/pbr_test_pbr.dds    packed PBR map: R=smoothness, G=metalness, B=AO, A=specular
- textures/pbr_test_luma.dds   emissive / self-illumination
- textures/pbr_test_hmap.dds   height map for parallax mapping
- textures/pbr_test_disp.dds   displacement source copy (not loaded by the engine)

Conversion
----------
Run from the repository root:

    /usr/bin/python3 scripts/convert_pbr_test_textures.py

The script regenerates all textures/pbr_test*.dds files from the source PNGs.

Channel notes:
- smoothness = 1 - roughness; packed into R, metalness into G, AO into B,
  specular into A (the documented _pbr/_gloss layout).
- The world shader samples the gloss/PBR map through colormap2D(), which
  decodes RGB with ConvertSRGBToLinear() and leaves alpha untouched. The
  packed RGB channels are therefore sRGB-encoded by the script so the shader
  receives the intended linear smoothness/metalness/AO values; alpha stores
  the linear specular value.
- Normal map: source orientation is kept as-is (PrimeXT expects DirectX-style
  tangent-space normals). The AI-generated maps are not aligned with the
  height map, so the orientation could not be verified automatically. If
  relief lighting looks inverted, rerun the script with --invert-normal-green.
- Height -> _hmap (parallax); displacement -> _disp (reference only, the
  current engine has no displacement/tessellation consumer).
- _luma is added as raw texture RGB (no sRGB decode); base color is sRGB and
  decoded by the shader.

Test map
--------
Source:    devkit/example_maps/pbr_test.map
Compiled:  maps/pbr_test.bsp
Material:  scripts/pbr_test.mat  ("reliefScale" 0.05, "reflectScale" 1.0)

The map is a closed room whose walls, floor, ceiling and pillars use the
pbr_test material (lowercase texture name; the compile tools are
case-sensitive on Linux). It contains a static light, three env_dynlight
lights (white, warm, cool), an env_cubemap at room center, and was baked with
pxrad -hdr. The loader checks _gloss, then _pbr, then _spec, so pbr_test_pbr.dds
exercises the _pbr suffix path.

Run:
    cd mod && ./primext_run -game primext -log -dev 1 -windowed +map pbr_test

PXWM variant: maps/pbr_test_pxwm.pxwm (same source map, built with
`pxcsg pbr_test_pxwm.map` followed by `pxbsp -format pxwm
pbr_test_pxwm.map`, then `pxvis` and `pxrad -hdr`). The direct
`pxcsg -format pxwm` path produced incomplete surface geometry for this map;
use the two-step build. The PXWM material loader now prefers external
`textures/<name>` files over WAD textures, matching BSP30, so the same
pbr_test material and PBR maps work in both map formats.

Stepwise checks and the PBR channel layout are documented in
documentation/docs/eng/pbr_test_map.md.

Verified results (spawn view, mean luminance): classic base 48.2, +normal
46.6, +gloss 55.7; PBR with all maps 17.9, PBR without gloss 26.6, PBR with
diagnostic metalness 0 / AO 1 map 27.7. Normal, gloss and height maps all
change the rendered image, so the packed channel decode works. PBR is darker
by design: it applies the physical albedo/pi diffuse factor and the pack is
strongly metallic in a dark closed room; metalness 0 raises PBR to 27.7.
Normal green orientation remains unverified against the AI height map; use
--invert-normal-green if bump lighting looks inverted.
