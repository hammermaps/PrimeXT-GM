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
- **`Spawn On Break (classname)`** (`spawnobject_name`) - Any other entity class
- **`Number of gibs`** (`m_iGibs`) - 0 depends on the size, -1 is none
- **`Gib scale`** (`gibscale`)
- **`Target when hit`** (`whenhit`) - Activated with each hit. The activator is a point at the place of the hit, its velocity is the direction of the shot, so `*locus` works in other entities
- **`Activator of the target`** (`target_activator`) - Who activates "Target on break": nobody, the breakable, or the attacker
- **`Accepted damage`** (`damagetype`) - Other damage has no effect
- **`Alternate texture when damaged`** (`switch_texture_when_damaged`) - Shows the alternate texture (`+a`) with half of the strength or less
- **`Sparks when hit`** (`spark_when_hit`)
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
- **`Hit direction to attacker`** - For "Target when hit", turns the direction around
- **`Only explosions`** - Nothing else breaks it. Not for `func_pushable`
- **`Not solid`** - Can be walked through
- **`Smoking gibs`**, **`Transparent gibs`**
