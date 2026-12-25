---
sidebar_position: 4
---
# pxmap2mdl
Makes a model from the brushes of a map. Build a house, a bridge or a rock formation in the map editor, convert it once and place it in other maps as often as you like, turned and scaled. Players and monsters can walk on it.

The tool needs the .NET 10 runtime. It is in `sdk/pxmaptools/` next to the game directory, `scripts/build_pxmaptools.sh` builds it from source. It calls [pxstudiomdl](./pxstudiomdl.md), which it finds in the `sdk/` directory.

## Usage

```sh
pxmap2mdl house.map --game path/to/primext
```

This writes:

- **`models/house.mdl`** - the model with its collision shape
- **`scripts/house.mat`** - lets the model use the detailed textures, normal and gloss maps of the map. `_luma` and `_hmap` files are copied to `textures/house/`.
- **`house_prefab.map`** next to the source map - the model as a solid [env_static](../entities/env_static.md) together with the lights, cubemaps and other point entities around it. Open it in the editor, copy everything and paste it into your map.

| Option | Meaning |
|--------|---------|
| `--name <name>` | Name of the model, otherwise that of the map |
| `--only <name>` | Only brushes of this `targetname` or class, can be repeated |
| `--box "x y z x y z"` | Only brushes with their middle in this area |
| `--origin "x y z"` | Place of the map that becomes the origin of the model. Without it a brush with the `ORIGIN` texture decides, otherwise the middle of the underside |
| `--grid <units>` | Longest edge of a triangle (128). Static models are lit at their corners: smaller values give finer light and more triangles. 0 leaves large faces whole |
| `--smooth <degrees>` | Edges below this angle look round (50) |
| `--curve <units>` | Accuracy of curves (1) |
| `--wad <file>` | Further WAD file, can be repeated. The WAD files of the map are searched for next to it, in the mod folder and in `valve` |
| `--compiler <file>` | Place of `pxstudiomdl` |
| `--keep <folder>` | Keeps the SMD and QC files and the textures |

## What becomes of the brushes

- Faces covered by other brushes and faces with `NULL` are left out. This makes the model smaller than the same brushes in a map.
- [Round shapes](../round_shapes.md) (`_round`) and curves (`patchDef2`) are converted too.
- `CLIP` brushes are invisible but solid, for example as a ramp over stairs. Unlike in a map they also stop bullets.
- `func_illusionary` and brushes with `zhlt_noclip` 1 are visible, but nothing collides with them.
- Textures with `{` keep their holes and are solid.
- Triggers, ladders and liquids are left out, models can't hold them. Put them into the target map.
- Doors and other moving brushes become a fixed part of the model. Use `--only` to choose what you need.

## The collision shape
The shape is stored in the model as a body part with the name `collision`, separate from what is drawn. Its first entry is empty, so it stays invisible; set `Submodel number` of the entity to 1 to look at it. Your own models can have it as well:

```
$body "body" "house"
$bodygroup "collision"
{
blank
studio "house_collision"
}
```

The game uses the shape for players, monsters, bullets and physics objects. Models without it collide with their visible triangles as before. The spawnflag `Solid if the model has a collision shape` of `env_static` only makes models with this part solid.

## Limits
The model and its collision shape may each have 16384 vertices and 65535 triangles. If the model is too large, the tool makes the grid coarser and reports it. For larger things use several models with `--box`.

A model is one object: it is drawn as a whole, even if only a corner is in view, and it does not hide what is behind it. Large buildings that fill the view belong into the map as brushes.

## Example
`sdk/example_maps/map2mdl/shed.map` is a small building with stairs, an arch and a fence, `map2mdl_test.map` shows it made of brushes next to the model.

Give the light compiler the full path of the map: `pxrad path/to/primext/maps/mymap`. With only a file name it does not find the models and their shadows and light are missing.
