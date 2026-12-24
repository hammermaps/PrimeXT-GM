# pushablemaker

Combines func_pushable and monstermaker. Creates pushable objects.

## Properties

- **`Name`** - Entity name
- **`Reflection`** - Entity reflection type in mirrors
- **`Global Entity Name`** - Global entity name
- **`Target on break`** - Target to activate when the object is broken
- **`Gibs Direction`** - Direction used for the object's gibs (directional or random)
- **`Delay before fire`** - Delay before the break target is fired
- **`Strength`** - Object health
- **`Material type`** - Object material type
- **`Gib model`** - Path to a custom model for fragments when the object breaks
- **`Spawn on break`** - Object to spawn when this object breaks, such as a health kit
- **`Explode magnitude`** - Explosion strength when the object breaks
- **`Render FX`** - Visual effect type for the brush
- **`Render Mode`** - Texture display mode
- **`FX Amount`** - Opacity (0 - transparent, 255 - opaque)
- **`FX Color`** - Brush color (depends on the selected Render Mode)
- **`Topcolor & Bottomcolor`** - Top and bottom colors from the palette
- **`ZHLT Lightflags`** - Lighting flags for the map compiler
- **`Light Origin Target`** - Light direction source
- **`Invisible`** - Enable/disable brush visibility
- **`Non Solid`** - Enable/disable brush collision
- **`Hull Size`** - Brush hull size
- **`Friction`** - Resistance to movement when the player pushes the object; higher values make it harder to push
- **`Buoyancy`** - Object buoyancy (how far the object sinks in water)
- **`Movement`** (`physics`) and **`Density`** - See [func_pushable](./func_pushable)
- **`Minimum light level`** - Minimum lighting level for the object
- **`Number of Pushables`** - Maximum number of crates this entity can produce before it is removed from the map
- **`Max Live Pushables`** - Maximum number of crates this entity can produce at once

## Spawnflags

- **`Start ON`** - Starts producing pushables immediately when the entity has a name (an unnamed maker always starts)
- **`Cyclic`** - Each activation creates one pushable instead of toggling production on and off
- **`Breakable`** - The spawned pushable can be broken
- **`Can Hold`** - The spawned pushable can be carried
- **`Precise shape`** - The spawned pushable uses BSP collision instead of a bounding box

## Notes

- Since the produced objects use the same model embedded directly in the map, they all have identical lighting and decals. In other words, a decal applied to one crate produced by the same **pushablemaker** will appear in the same place on all the other crates. This is a fundamental limitation that cannot be overcome.
- A **Number of Pushables** value of 0 produces an unlimited number of crates.
- A **Max Live Pushables** value of 0 allows an unlimited number of crates to exist at once.
