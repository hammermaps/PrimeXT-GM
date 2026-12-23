# func_conveyor

A brush entity used to create a conveyor.
The conveyor pushes the player at a specified speed and in the direction set by the "Angle" property.
To create the illusion of a moving conveyor, cover it with a texture whose name starts with `SCROLL`.

## Properties

- **`Name`** - Entity name
- **`Parent`** - Name of the entity this entity will be attached to
- **`Global Entity Name`** - Global entity name
- **`Reflection`** - Entity reflection type in mirrors
- **`Pitch Yaw Roll`** - Brush rotation angles
- **`Render Mode`** - Texture display mode
- **`Render FX`** - Visual effect type for the model
- **`FX Amount`** - Opacity level (0 - transparent, 255 - opaque)
- **`FX Color`** - Model color overlaid on the texture
- **`Topcolor & Bottomcolor`** - Top and bottom colors from the palette
- **`ZHLT Lightflags`** - Lighting flags for the map compiler
- **`Light Origin Target`** - Light direction source
- **`Invisible`** - Enable/disable brush visibility
- **`Non Solid`** - Enable/disable brush collision
- **`Conveyor Speed`** - Conveyor speed
- **`Minimum Light level`** - Minimum light level

## Spawnflags

- **`No Push`** - Moves only items, not the player
- **`Not Solid`** - The conveyor has no physical collision with other objects
- **`Start Off`** - Off by default
