# env_snow

Snow that can be turned on and off. It falls everywhere below the sky, or with the flag `Localized` only around one place.

It works like [env_rain](env_rain.md) with the new keys, see there for the description. Snow covers the ground when it falls everywhere.

## Properties

- **`Name`** - Entity name. Without one, it is active from the start
- **`Drops for each period`** (`intensity`) and **`Period`** (`update_period`) - Together they are the amount: 150 every 0.5 seconds is normal
- **`Color`** (`rendercolor`) - Without a color it has the color of the sky. Only for a limited area
- **`Visibility`** (`renderamt`) - Only for a limited area
- **`Distance from the center`** (`distance`), **`Lowest start`**, **`Highest start`** (`min_height`, `max_height`) - The area with `Localized`. The flakes begin in the middle between both heights and fall to the ground
- **`Place`** (`position`) - Center as [map value](../map_values.md), it may move

## Spawnflags

- **`Start active`**
- **`Localized`** - Only around the entity
- **`Distance is a radius`** - The area is round, not square

## Keys for rain and snow at a place or in a volume

These have an effect with the flag "Localized" and in `func_rainvolume`/`func_snowvolume`:

- `splash_rendercolor`, `ripple_rendercolor` (rain): colour of the splashes on the ground and on water.
- `raindrop_min_speed`/`raindrop_max_speed`, `snowflake_min_speed`/`snowflake_max_speed`: falling speed.
- `snowflake_min_size`/`snowflake_max_size`: size of the flakes, compared to the usual 2 to 2.5.
- Flag 128: no splashes on water. Flag 512: fall through water.

Sprites, wind puffs and light modes of featureful maps are ignored, the drops and flakes are drawn by the renderer.
