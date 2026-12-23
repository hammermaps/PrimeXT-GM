# button_target

A brush entity. A button similar to [func_button](./func_button), but it can also be activated by shooting it.
To activate button_target, shoot it or, with the "Use Activates" flag checked, press the "Use" button ("E" by default).

## Properties

- **`Target`** - Name of the entity activated by the button
- **`Parent`** - Name of the entity this object will be attached to
- **`Reflection`** - Entity reflection type in mirrors
- **`ZHLT Lightflags`** - Lighting flags for the map compiler
- **`Light Origin Target`** - Light direction source
- **`Invisible`** - Enable/disable brush visibility
- **`Non Solid`** - Enable/disable brush collision
- **`Master`** - Name of the multisource object
- **`Render FX`** - Visual effect type for the brush
- **`Render Mode`** - Texture display mode
- **`FX Amount`** - Opacity level (0 - transparent, 255 - opaque)
- **`FX Color`** - Brush color (depends on the selected Render Mode)

## Spawnflags

- **`Use Activates`** - If checked, press the "Use" key to activate the button
- **`Start On`** - If checked, the button initially uses the texture corresponding to its pressed state
