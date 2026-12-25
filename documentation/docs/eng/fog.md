---
sidebar_position: 16
---

# Fog

Fog in the distance hides the edge of large outdoor maps and blends them with the sky. It is set in the map properties (`worldspawn`):

- **`Global Fog (R G B D)`** (`fog`) - Color and density, each from 0 to 255. A density of 0 turns the fog off. Large outdoor maps need small values: with 6, half of the light is lost after about 3300 units, with 20 after 1000 units.
- **`Fog starts at this distance`** (`fog_start`) - The area up to this distance stays clear. 0 (default) starts at the viewer.
- **`Fog height on the sky`** (`fog_height`) - How far the fog reaches up on the sky. The horizon disappears in the fog, higher parts get clearer. Larger values cover more of the sky. 0 (default) covers all of it evenly.

`fog_start` and `fog_height` are read by the renderer from the map file, `fog` is sent by the server.

```
"fog" "168 190 206 6"
"fog_start" "900"
"fog_height" "700"
```

These values are used by `devkit/example_maps/foliage_test.map`. Pick a color that is close to the horizon of the sky picture.

The fog also weakens dynamic lights and the sun in the distance. Particles and sprites aren't covered by it.

To change only these values in a compiled map, run `pxcsg` with `-onlyents` and the same `-format` as before. PXWM maps also need the `.pxb` file of the last compilation next to the map.

Under water, the color and density of the water entity (`rendercolor`, `renderamt`) are used instead.

Fog that is turned on and off while the map runs is made with [env_fog](entities/env_fog.md).
