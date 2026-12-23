# env_physbox

A rigid-body physics object for studio models. It can interact with other objects and with the player.

:::tip Tip
To use a brush object with rigid-body physics, use [`func_physbox`](/docs/eng/entities/func_physbox) instead of `env_physbox`.
:::

## Properties

- **`Name`** - Entity name
- **`Reflection`** - How the entity is reflected in mirrors (0 - allow reflections, 1 - do not reflect in mirrors, 2 - show only in mirrors)
- **`Render FX`** - Visual effect type for the model
- **`Render Mode`** - Texture display mode
- **`FX Amount`** - Opacity (0 - transparent, 255 - opaque)
- **`FX Color`** - Color overlaid on the model texture
- **`Topcolor & Bottomcolor`** - Top and bottom palette colors
- **`Pitch Yaw Roll`** - Model rotation angles
- **`Target on break`** - Name of the target activated when the object enters a trigger
- **`Model`** - Path to the model file (`.mdl`)
- **`Scale`** - Model scale (1.0 is normal size)
- **`Strength`** - Object health
- **`Material type`** - Object material type
- **`Density`** - Object density in kg/m^3
- **`Spawn On Break`** - Item spawned when the object breaks
- **`Explode Magnitude`** - Explosion strength when the object breaks (0 means no explosion)
- **`Gib model`** - Path to a custom model for debris when the object breaks

## Spawnflags

- **`Breakable`** - The object can be broken
- **`Crowbar`** - One crowbar hit breaks the object
- **`Holdable`** - The player can pick up, carry, and drop the object with the Use button
