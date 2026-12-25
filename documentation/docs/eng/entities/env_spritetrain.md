# env_spritetrain

A sprite or model that moves along a path whose corner points are set with [path_corner](./path_corner).

## Properties

- **`Name`** - Entity name
- **`Reflection`** - How the entity is reflected in mirrors
- **`Render FX`** - Visual effect type
- **`Render Mode`** - Texture display mode
- **`FX Amount`** - Opacity (0 - transparent, 255 - opaque)
- **`FX Color`** - Color (depends on the selected Render Mode)
- **`Topcolor & Bottomcolor`** - Top and bottom palette colors
- **`Pitch Yaw Roll`** - Angles
- **`First stop target`** - Name of the first **path_corner** the sprite moves to when activated
- **`Speed`** - Sprite movement speed to the next **path_corner** (**path_corner** can permanently change the sprite's speed).
- **`Framerate`** - Sprite frame animation speed
- **`Sprite name`** - Path to a custom sprite
- **`Scale`** - Sprite scale

## Spawnflags

- **`Start On`** - Starts enabled and moving
- **`Initially on`** - Moves from the start, even with a name

## Notes

- The entity honors all path_corner settings, like a real func_train. When it reaches a path_corner with a nonzero delay or the SF_WAIT_FOR_RETRIGGER spawnflag, it stops according to that setting but continues animating the sprite.
- Deactivating it stops movement and hides the model.
