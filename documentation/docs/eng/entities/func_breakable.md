# func_breakable

A brush entity representing a destructible object.

## Properties

- **`Name`** - Entity name
- **`Global Entity Name`** - Global entity name
- **`Target on break`** - Name of the object activated when this object is destroyed
- **`Strength`** - Strength of the destructible object
- **`Material type`** - Material type
- **`Gibs direction`** - Direction the pieces scatter: `Random`, or `Relative to Attack` to throw them away from the attacker
- **`Delay before fire`** - Time in seconds between the object's destruction and activation of the object specified by "Target on break"
- **`Gib model`** - Model of the destructible object (.mdl)
- **`Spawn on break`** - Object that appears after destruction
- **`Explode magnitude`** - Explosion strength when the object is destroyed (set to 0 for no explosion)
- **`Parent`** - Name of the entity to attach to
- **`Reflection`** - How the entity is reflected in mirrors
- **`Render FX`** - Visual effect type for the model
- **`Render Mode`** - Texture display mode
- **`FX Amount`** - Opacity (0 - transparent, 255 - opaque)
- **`FX Color`** - Model color applied over the texture
- **`Topcolor & Bottomcolor`** - Top and bottom palette colors
- **`ZHLT Lightflags`** - Lighting flags for the map compiler
- **`Light Origin Target`** - Light direction source
- **`Invisible`** - Enable/disable brush visibility
- **`Non Solid`** - Enable/disable brush collision
- **`Minimum Light level`** - Minimum light level

## Spawnflags

- **`Only trigger`** - Can only be destroyed when activated by another object (a trigger)
- **`Touch`** - Destroyed on touch
- **`Pressure`** - Destroyed by pressure
- **`Instant crowbar`** - Destroyed by one crowbar hit
