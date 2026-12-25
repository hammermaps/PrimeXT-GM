# env_beam
Used to create various kinds of beams, with many settings.

:::tip Tip
If no endpoint is specified, the beam appears at the start point and fires in a random direction until it hits an obstacle.
If neither a start nor an endpoint is specified, the beam appears chaotically around the entity's location (this can be used, for example, to create lightning or a teleport effect).
:::

## Properties
- **`Name`** - Entity name
- **`Target`** - Name of the object to activate
- **`Start Entity`** - Name of the object used as the beam's start point. If undefined, the beam chooses a random surface within its radius as the start point
- **`Ending Entity`** - Name of the object used as the beam's endpoint
- **`Render FX`** - Visual effect type
- **`Brightness`** - Beam brightness (opacity)
- **`Beam color`** - Beam color
- **`Radius`** - Radius, 256 by default
- **`Life`** - How long the beam is visible, in seconds (set to 0 so the beam does not disappear)
- **`Width of beam`** - Beam width (0-255)
- **`Amount of noise`** - How crooked the beam is. Values (0-255), where 0 is a completely straight beam
- **`Sprite name`** - Name of the sprite used as the beam texture
- **`Texture scroll rate`** - Sprite texture scroll speed
- **`Frames per 10 seconds`** - Beam animation speed
- **`Starting frame`** - Frame at which the animation starts
- **`Strike again time`** - If "Life" > 0, sets how often the beam appears, in seconds
- **`Damage / second`** - Damage dealt when passing through the beam; a negative value restores health

## Spawnflags
- **`Start On`** - If the beam has a name, it is off when the map starts. Check this flag to start the beam enabled
- **`Toggle`** - Toggle the beam with a button or another trigger
- **`Random Strike`** - The delay between beam appearances is a random value from zero (0) to the value specified in "Strike again time"
- **`Ring`** - Creates a ring-shaped beam
- **`StartSparks`** - Sparks appear where the beam starts
- **`EndSparks`** - Sparks appear where the beam ends
- **`Decal End`** - The beam leaves dark marks where it hits (*bug*)
- **`Shade Start`** - The start of the beam is shaded
- **`Shade End`** - The end of the beam is shaded
- **`Solid`** - Beam collision
- **`Sine noise`** - The beam waves evenly instead of jittering
