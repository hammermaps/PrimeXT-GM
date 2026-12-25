# env_model

An entity for placing studio models on a map. Use it for animated or moving models. For other cases, env_static is preferable. This entity can be used with the parent system.

## Properties

- **`Name`** - Entity name
- **`Model name`** - Path to the studio model file (`.mdl`)
- **`Pitch Yaw Roll`** - Model rotation angle
- **`Reflection`** - How the entity is reflected in mirrors (0 - allow reflections, 1 - do not reflect in mirrors, 2 - show only in mirrors)
- **`Parent`** - Name of the entity this model is attached to
- **`Render FX`** - Visual effect type for the model
- **`Render Mode`** - Texture display mode
- **`FX Amount`** - Opacity (0 - transparent, 255 - opaque)
- **`FX Color`** - Color overlaid on the model texture
- **`Topcolor & Bottomcolor`** - Top and bottom palette colors
- **`Animation Sequence`** - Animation number
- **`Skin`** - Model skin number
- **`Body`** - Submodel number
- **`Scale`** - Model scale (applies to all three axes)
- **`Sequence when on`** - Animation number when enabled
- **`Behaviour when on`** - Animation behavior while enabled
- **`Sequence when off`** - Animation number when disabled
- **`Behaviour when off`** - Animation behavior while disabled

## Spawnflags

- **`Initially Off`** - Model behavior is disabled by default
- **`Drop to floor`** - Drops the model to the floor if it is elevated
- **`Solid`** - Enables model collision with other physical objects and the player
- **`New lighting`** - Marks the model as a static entity for the client renderer; ignored when the model has a **`Parent`**
- **`Disable shadows cast (for dynamic lights)`** - Disables shadows cast by the model from dynamic lights

## Notes

1. When using the parent system, place the model accurately in the map editor so the game engine can interpret the attachment correctly. For example, when attaching a studio model of a door to func_door_rotating, place it directly inside the entity to avoid errors as the entity moves.
2. env_model collision can interact poorly with the parent system. If collision is enabled and the model follows another object, the model's physical hull remains in place.
3. **`Topcolor & Bottomcolor`** works only with models that contain remap textures, where part of the palette can be replaced with user-defined values. This is mainly used to color players on different teams, but can also be used in single-player. The textures are identified by their names and palette distribution. This option also increases level load time because the engine must create texture copies.

:::info Note
A model that partly sticks in a wall or a floor gets its light from the nearest free place around it. On BSP30 maps models with their origin inside of a wall are not visible.
:::
