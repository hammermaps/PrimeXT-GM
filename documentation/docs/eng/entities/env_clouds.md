# env_clouds
Clouds that drift over the sky. They are drawn in front of the sky picture in two layers that move at different speeds, so no 3D skybox is needed. They also show in water reflections.

## Clouds of the weather
Without this entity nothing has to be done: when [env_rain](./env_rain.md) or `env_snow` of the whole map is on, clouds gather and the sky picture turns grey. Rain brings dark, fast clouds, snow bright and slow ones. The stronger the weather, the denser they are, and they clear up again when it stops. Rain volumes and weather limited to a place leave the sky alone.

## Properties
- **`Name`** - Entity name. Triggering turns the clouds on and off.
- **`Pitch Yaw Roll`** - The yaw is the direction of the wind.
- **`coverage`** - Share of the sky behind clouds, 0 to 1 (0.5). 0 keeps the sky clear, also in rain.
- **`darkness`** - How dark the thick parts are, 0 to 1 (0.5)
- **`overcast`** - Greys out the sky picture, 0 to 1 (0). The sun disc and its shafts fade with it.
- **`brightness`** - 0 to 3 (1). The clouds take their light from the sky, so they are dark at night by themselves.
- **`rendercolor`** - Color of the clouds, `0 0 0` is white
- **`windspeed`** - 1 is usual
- **`cloudscale`** - Size of the clouds, 1 is usual
- **`horizon`** - Degrees above the horizon where the clouds begin (3). Raise it to keep mountains of the sky picture free.
- **`lightning`** - Flashes in the clouds per minute (0). Only light, add sounds with [ambient_generic](./ambient_generic.md).
- **`texture`** - Own cloud picture instead of the built-in one, for example `gfx/env/my_clouds`. Gray and repeating without a seam, white is the thickest.
- **`fadetime`** - Seconds to change to these clouds or back (10)

## Spawnflags
- **`Start active`** - A named entity is off otherwise; an entity without a name is always on.

While an entity is on, it decides and the weather does not. With several the one switched on last counts.

## Console
`r_sky_clouds 0` turns all clouds off, `r_sky_clouds_coverage` 0 to 1 overrides the coverage for tests (-1 = as usual).

The idea comes from the sky rooms of Spirit of Half-Life, where a scrolling brush passes by.
