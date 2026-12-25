# env_shooter

This entity ejects models and sprites.

## Properties

- **`Name`** - Entity name
- **`Pitch Yaw Roll`** - Entity angles
- **`Parent`** - Name of the entity to attach to
- **`Number of Gibs`** - Number of pieces ejected per activation
- **`Delay between shots`** - Time in seconds before the next piece is ejected. 0 is 0.1 seconds, -1 shoots all at once
- **`Gib Velocity`** - Ejection speed of the pieces. A number or the name of an entity with a number
- **`Shoot from`** (`m_iszPosition`) - Position as [map value](../map_values.md), this entity if empty
- **`Shoot to`** (`m_iszVelocity`) - Direction or velocity as [map value](../map_values.md), the angles of this entity if empty. `Gib Velocity` is a factor then
- **`Course Variance`** - Determines how far the flying pieces deviate from a straight line
- **`Gib Life`** - Time in seconds that ejected pieces remain on the ground
- **`Render FX`** - Visual effect type
- **`Render Mode`** - Texture display mode
- **`FX Amount`** - Opacity (0 - transparent, 255 - opaque)
- **`FX Color`** - Color (depends on the selected Render Mode)
- **`Topcolor & Bottomcolor`** - Top and bottom palette colors
- **`Model or Sprite name`** - Model or sprite name
- **`Gib Name`** - Name assigned to each piece
- **`Target for Gib`** - Target fired when each piece spawns; the piece itself is the target's activator
- **`Material Sound`** - Sound played when a piece hits the ground
- **`Gib Scale`** - Scale (for models and sprites)
- **`Gib Skin`** - Skin selected for the piece. -1 selects a random skin
- **`Gib Body`** - Body selected for the piece. -1 selects a random body
- **`Gib Frame`** - Frame number (for models and sprites)
- **`Behaviour of children`** - Simulated physics behavior (see [Physics behavior](#physics-behavior))
- **`Blood color`** - Gib blood color
- **`Friction`** - Friction applied to spawned gibs
- **`Fire on Collision`** - Target fired when a spawned gib collides with a world surface
- **`Fire on Collision (noworld)`** - Target fired when a spawned gib collides with another entity
- **`Shot size (X Y Z) depr.`** - Size of spawned shots; this key is deprecated

## Spawnflags

- **`Repeatable`** - Allows the entity to be activated multiple times
- **`Fade in the air`** - Gibs disappear after their life time, even if they still fly
- **`Start at once`** - Shoots together with the trigger, not in the next frame. Important if the position belongs to an entity that disappears

## Physics behavior

0. Normal gib physics
1. Sticks to a wall on first contact (including moving objects)
2. NOCLIP, collides with nothing
3. FLYMISSILE, ignores gravity and uses a special hull for collision checks
4. BOUNCEMISSILE, bounces off walls, ignores gravity, and uses a special hull for collision checks
5. TOSS, does not use extra-bounce, simply slides along the floor; affected by gravity
6. PHYSIC, uses the physics engine for simulation
