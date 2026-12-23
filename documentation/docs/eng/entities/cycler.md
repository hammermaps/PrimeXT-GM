# cycler

An entity for placing studio models on a map.

:::tip Tip
This is an obsolete way to place models on a map. Use the [`env_model`](./env_model) or [`env_static`](./env_static) entity instead.
:::

## Properties

- **`Name`** - Entity name
- **`Parent`** - Name of the entity this object will be attached to
- **`Reflection`** - Entity reflection type in mirrors
- **`Pitch Yaw Roll`** - Rotation angles
- **`Animation Sequence`** - Animation number
- **`Model`** - Model path (studio model or sprite)
- **`Scale`** - Model scale
- **`Render FX`** - Visual effect type
- **`Render Mode`** - Texture display mode
- **`FX Amount`** - Opacity level (0 - transparent, 255 - opaque)
- **`FX Color`** - Color (depends on the selected Render Mode)
