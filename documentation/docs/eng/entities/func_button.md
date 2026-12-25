# func_button

A brush entity that acts as a button and can activate other objects (for example, to open doors).
When pressed, the button moves in the direction specified by "Angle" by a distance equal to its thickness.

## Properties

- **`Global Entity Name`** - Global entity name
- **`Name`** - Entity name
- **`Target`** - Name of the object to activate
- **`Parent`** - Name of the entity to attach to
- **`Pitch Yaw Roll`** - Brush angles (Y Z X)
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
- **`Speed`** - Speed at which the button moves when pressed; default is 5 (has no effect when the "Don't move" flag is set)
- **`Health`** - Button strength, default is 1. To press the button by shooting it, set this to a value greater than 0. The button is pressed once the damage exceeds this value
- **`Lip`** - Set the additional distance in units that the button moves when pressed, either farther or less than its thickness. Positive and negative values are supported
- **`Master`** - Name of the multisource object
- **`Sounds`** - Sound played on press
- **`Delay before reset`** - Time in seconds before the button can be pressed again (set to "-1" to allow pressing only once)
- **`Delay before trigger`** - Time in seconds between pressing the button and activating the object specified by "Target"
- **`Locked sound`** - Sound for a locked button
- **`Unlocked sound`** - Unlock sound
- **`Locked sentence`** - Sentence played when locked
- **`Unlocked sentence`** - Sentence played when unlocked
- **`Minimum Light level`** - Minimum light level

## Spawnflags

- **`Don't move`** - The button stays still when pressed and activates instantly
- **`OnlyDirect`** - Button can only be activated from one side
- **`Toggle`** - The button stays pressed after activation; press it again to release
- **`Sparks`** - Sparks spray in different directions from the inactive button
- **`Only Laser`** - Button can only be activated by a laser hit
- **`Touch activates`** - Button is pressed on touch

More keys are described in [Doors, buttons and lifts](../moving_brushes.md).
