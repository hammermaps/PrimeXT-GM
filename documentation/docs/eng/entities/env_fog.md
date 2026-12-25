# env_fog

Fog that can be turned on and off while the map runs. As long as it is active it replaces the [fog of the map](../fog.md).

## Properties

- **`Name`** - Entity name. Without one, the fog is active from the start
- **`Color`** (`rendercolor`)
- **`Type`** (`fogtype`) - The renderer has one kind of fog. The other types are converted so that half of the light is lost at the same distance, the shape of the curve differs a little.
- **`Density`** (`density`) - Good values are 0.0005 (mist) to 0.01 (thick). With 0, the end distance is used
- **`Fog starts at this distance`** (`startdist`)
- **`End of linear fog`** (`enddist`) - Only for the type `Linear`, three quarters of the light are lost there
- **`Fog height on the sky`** (`fog_height`) - Like `fog_height` of the map, only with the flag `Affect the sky`
- **`Fade in time`**, **`Hold time`**, **`Fade out time`** - In seconds. The fog goes out by itself after the hold time, unless it is 0

## Spawnflags

- **`Start active`**
- **`Affect the sky`** - Otherwise the sky stays clear

## Notes

- Only one fog exists at a time. The one that was triggered last is visible, turning it off returns to the fog of the map.
- Fog is saved and sent to players who join later.
