---
sidebar_position: 3
---
# pxterrain
Generates landscapes for maps: hills, mountains, craters, roads and rocks. It also paints matching skies and textures. The result is ordinary brushes in a `.map` file, so it works with every map format, can be opened in the editor and is lit and compiled like the rest of the map.

The tool needs the .NET 10 runtime. It is in `sdk/pxmaptools/` next to the game directory, `scripts/build_pxmaptools.sh` builds it from source.

## Usage

```sh
pxterrain build terrain.json base.map out.map       # add the landscape to a map
pxterrain image terrain.json preview.png            # picture of the heights
pxterrain heights terrain.json heights.csv          # heights as numbers, for scripts
pxterrain sky sky.json gfx/env name                 # six pictures of a sky
pxterrain textures textures.json textures my.wad my.mat  # textures, their WAD and material file
```

`build` copies `base.map` and puts the landscape between the lines `// pxterrain begin` and `// pxterrain end`. If you use the result as the base again, the old landscape is replaced and everything else stays. The same description and `seed` always give the same landscape.

## The description
A JSON file; comments with `//` are allowed and unknown names are reported as errors. All lengths are units.

```json
{
	"min": [-2048, -2048], "size": [4096, 4096], "cell": 128, "seed": 4,
	"features": [
		{ "type": "noise", "height": 70, "scale": 1500 },
		{ "type": "border", "height": 330, "width": 800, "rough": 0.6 },
		{ "type": "crater", "at": [600, 600], "radius": [800], "depth": 500, "height": 70 },
		{ "type": "path", "points": [[-1800, -1500], [0, -900], [1800, -1000]], "width": 300 }
	],
	"materials": [
		{ "texture": "CLIFF", "slope": [38, 90] },
		{ "texture": "GRASS" }
	],
	"sky": { "bottom": -900, "top": 1600 }
}
```

- **`min`**, **`size`** - Lower left corner and size of the area. Both must be multiples of `cell`.
- **`cell`** - Edge of a ground cell. Every cell becomes two brushes, so half the size means four times as many. 96 to 128 is a good value.
- **`base`** - Height of the ground before the first feature
- **`thickness`** - Depth of the brushes below the ground (64)
- **`entity`** - Entity for the ground, `func_detail` by default. An empty text puts it into the world, which cuts the visibility into many pieces.
- **`clear`** - Boxes `[x, y, z, x, y, z]` that stay free below the ground, for tunnels and rooms
- **`cliffTexture`**, **`cliffScale`** - Texture of vertical steps, see `cells`
- **`sky`** - Walls and ceiling with the sky texture around the area (`texture`, `bottom`, `top`, `wall`)

### Features
Features are applied one after another. A `path` or `flatten` therefore belongs behind the mountains it cuts through.

| `type` | Effect | Values |
|--------|--------|--------|
| `noise` | Rolling ground | `height`, `scale`, `octaves` |
| `ridges` | Sharp ridges | `height`, `scale`, `octaves` |
| `mountain` | A single mountain | `at`, `radius`, `height`, `rough`, `scale` |
| `range` | Mountains along a line | `points`, `width`, `height`, `rough`, `scale` |
| `mesa` | Table mountain with steep walls | `at`, `radius`, `height`, `falloff` |
| `crater` | Crater with a rim | `at`, `radius`, `depth`, `height` of the rim, `rough` |
| `border` | Raises the edge of the area, hides the end of the map | `height`, `width`, `rough`, `scale` |
| `flatten` | Even place for buildings | `at` and `radius`, or `rect`; `height`, `falloff` |
| `path` | Road along points `[x, y]` or `[x, y, height]` | `points`, `width`, `falloff` |
| `terrace` | Steps | `step`, `amount` 0-1 |
| `smooth` | Evens out | `amount` 0-1, `iterations` |
| `erosion` | Lets steep slopes slide down | `amount` 0-1, `iterations` |
| `heightmap` | Adds a gray PNG, white is `height` | `file`, `height` |

`radius` takes two numbers for an ellipse, `seed` gives a feature its own randomness. `cells` (`[x, y, x, y]`) limits a feature to the cells inside; at the border a vertical step remains, for example for the front of a tunnel. `smooth` and `erosion` can't be limited.

### Materials and rocks
The first entry of `materials` that fits is used: `slope` is a range in degrees (0 is flat), `height` a range of heights, `near` a circle `[x, y, radius]`. The last entry should have no conditions.

`rocks` scatters stones: `texture`, `count`, `radius` (smallest and largest), `rect`. Circles in `avoid` (`[x, y, radius]`) and lines in `avoidLines` (`[x, y, x, y, distance]`) stay free.

## Skies and textures
A sky is described by color gradients (`gradient`, `gradientAway`), `sun`, `clouds` and mountains on the `horizon`. If the painted sky already has a sun, set `sky_sun` of [worldspawn](../entities/worldspawn.md) to 0.

Textures repeat without seams. `kind` is `rock`, `concrete`, `metal`, `planks`, `cloth`, `camo`, `fence`, `lamp` or `panel`. The tool writes a small version into the WAD file and the detailed one into the texture folder, together with these maps:

| File | Content | Setting of the texture |
|------|---------|------------------------|
| `_norm` | Normal map | `bump`, strength of the relief, 0 writes none |
| `_pbr` | Red smoothness, green metal, blue occlusion in the joints, half size | `smooth` 0-1 (-1 writes none), `metal` 0-1. Rust and gaps become matte by themselves |
| `_hmap` | Height map for parallax relief, half size | `relief`, the `reliefScale` of the material, 0 (default) writes none |
| `_luma` | Glowing parts | written for lamps and panels |

The optional material file holds `smoothness` and `reliefScale` of every texture; put it into the `scripts` folder of the game. The gloss maps take effect with `gl_specular 1`, the relief with `gl_parallax` above 0. Relief costs speed, use it only on surfaces one looks at closely.

## Example
`sdk/example_maps/cold_start` contains a complete landscape with a crater, a base and a tunnel. `build.sh` creates the map, `build.sh all` also the sky and the textures.
