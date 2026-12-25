# env_smoker

Blows smoke or another sprite animation.

## Properties

- **`Name`** - Entity name. Without a name, it always smokes
- **`Number of clouds`** (`health`) - 0 smokes until it is turned off
- **`Size`** (`scale`), **`Unit of the size`** (`scale_unit_type`) - `1` is a factor, `0` tenths as in Half-Life
- **`Growth`** (`scale_speed`) - Growth for each second, 1 is the first size. A negative value shrinks the clouds
- **`Random distance`** (`dmg`) - Spreads the clouds around the place
- **`Shortest delay`** (`dmg_take`), **`Longest delay`** (`dmg_save`) - Seconds between two clouds
- **`Sprite`** (`model`) - Smoke of Half-Life if empty
- **`Framerate`** - A cloud disappears at the end of its animation, so a low value keeps it longer
- **`Speed`**, **`Height above the entity`** (`frags`)
- **`Blow to`** (`target`) - Position as [map value](../map_values.md)
- **`Direction`** (`direction`) - Direction as [map value](../map_values.md), replaces `Blow to`
- **`Blow from`** (`position`) - Position as [map value](../map_values.md), this entity if empty
- **`Render Mode`**, **`FX Amount`**, **`FX Color`** - Dark gray smoke if nothing is set

## Spawnflags

- **`Start On`**
- **`Repeatable`** - Can be triggered again after its number of clouds
- **`Use the angles`** - Blows to where the entity points. Otherwise the smoke rises
- **`Fade out`** - The clouds become transparent until the end of the animation
