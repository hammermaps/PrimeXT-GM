# func_rainvolume

Rain inside of a brush, also below a roof. The brush itself is not visible. [env_rain](env_rain.md) does the same without a brush.

## Properties

- **`Name`** - Entity name. Without one, it is active from the start
- **`Drops for each period`** (`intensity`) and **`Period`** (`update_period`) - Together they are the amount: 150 every 0.3 seconds is normal
- **`Color`** (`rendercolor`) - Without a color it has the color of the sky. Only for a limited area
- **`Visibility`** (`renderamt`) - Only for a limited area
- **`Place`** (`position`) - Center as [map value](../map_values.md), it may move. The brush itself if empty

## Spawnflags

- **`Start active`**
- **`No splashes`**

## Notes

- It ends at the bottom of the brush, so let the brush end at the ground or at the surface of the water.
- It does not make the ground wet or white, and the wind has no influence.
