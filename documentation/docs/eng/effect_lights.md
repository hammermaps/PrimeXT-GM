---
sidebar_position: 28
---

# Effect Lights

Sprites, models and beams that glow also light up their surroundings: explosions, teleport effects, rockets, energy balls, spores, shock beams, lightning and the beams of the gauss and the gluon gun. The light belongs to what is visible, so it moves smoothly, fades with the animation and needs no network traffic. It works on PXWM and BSP30 maps, also on the original ones.

The file `scripts/effect_lights.json` in the game folder says what glows:

```json
{
    "entities": {
        "sprites/exit1.spr": { "radius": 300, "brightness": 4 },
        "models/rpgrocket.mdl": { "radius": 280, "brightness": 4, "flicker": 0.2, "color": [255, 170, 90] }
    },
    "beams": {
        "sprites/lgtning.spr": { "radius": 220, "brightness": 3.5, "flicker": 0.3 }
    }
}
```

`entities` are the files of sprites and models, `beams` the sprites of beams. Beams shorter than 64 units are weaker, in proportion to their length. Upper and lower case don't matter.

| Key | Meaning |
| --- | --- |
| `radius` | Reach in units at a scale of 1, 1 to 2000. It grows with the square root of the scale of the sprite. Required. |
| `brightness` | 0 to 20, default 1. |
| `flicker` | 0 to 1, default 0. |
| `shadows` | `true` lets the light cast shadows, which costs more. Default `false`. |
| `blast` | `true` marks the sprite of an explosion: when a temporary sprite of this name appears, the client adds a flash, a shock wave which bends the picture and drifting lit smoke. `r_blast_effects 0` switches this off. Needs `r_effect_lights`. Default `false`. |
| `color` | `[r, g, b]`, `"#rrggbb"` or a number. Without it, the color is measured from the sprite; models are white. |

The color is multiplied by the render color of the entity, the brightness by its transparency (`renderamt`) and by the brightness of the current frame. A beam gives light at its end, a long one also in its middle.

Lamps of a map are not in the list: glow sprites such as `glow01.spr` only decorate a light that is already in the lightmap. If you use a sprite of the list as a decoration and don't want a light, use a copy of the file with another name.

`r_effect_lights_reload` reads the file again while the game is running. The console names mistakes in the file.

## Other lights

A light that the server sends at the same place, for example the `light` of a [warpball](warpballs.md) or of a [visual](visuals.md), replaces the automatic one unless it is much weaker. With `r_effect_lights 0` only those lights and the simple flashes of the engine are left.

## Performance

`r_effect_lights` (default 24, at most 32) is the number of effects that give light at the same time, the most important ones first. The quality levels set 8, 16, 24 and 32. `r_light_budget` limits all dynamic lights together, see [renderer performance](renderer_performance.md). 24 energy balls in view, with a light budget of 16, took 0.16 ms on an RTX 5060 and 0.85 ms on an Iris Xe (1280x720).
