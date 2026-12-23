# func_physbox
A brush entity with rigid-body physics simulation. It can interact with other objects and the player. An origin brush is required for it to work correctly.

:::tip Tip
If you need to use a model with rigid-body physics, use the [`env_physbox`](/docs/eng/entities/env_physbox) entity instead of `func_physbox`.
:::

## Properties
- **`Name`** - Entity name
- **`Reflection`** - Entity reflection type in mirrors (0 - allow reflections, 1 - do not reflect in mirrors, 2 - display only in mirrors)
- **`Render FX`** - Visual effect type for the brush
- **`Render Mode`** - Texture display mode
- **`FX Amount`** - Opacity level (0 - transparent, 255 - opaque)
- **`FX Color`** - Brush color (depends on the selected Render Mode)
- **`Topcolor & Bottomcolor`** - Top and bottom colors from the palette
- **`Pitch Yaw Roll`** - Object rotation angles
- **`ZHLT Lightflags`** - Lighting flags for the map compiler
- **`Light Origin Target`** - Light direction source
- **`Invisible`** - Enable/disable brush visibility
- **`Non Solid`** - Enable/disable brush collision
- **`Target on break`** - Name of the target activated when the object breaks
- **`Strength`** - Object health
- **`Material type`** - Object material type
- **`Gib model`** - Path to a custom debris model used when the object breaks
- **`Density (kg/m^3)`** - Density used to calculate the object mass
- **`Spawn On Break`** - Item spawned when the object breaks
- **`Explode Magnitude (0=none)`** - Explosion magnitude when the object breaks; 0 disables the explosion

## Spawnflags
- **`Breakable`** - The object can be broken
- **`Crowbar`** - The object breaks with one crowbar hit
- **`Holdable`** - The player can pick up, carry, and drop the object using the Use button

## Notes
- To create **func_physbox**, place an **origin** brush at its center: create a box, place an **origin** brush in the center, select both the box and **origin**, then create the **func_physbox** brush entity.
- Brush entities cannot move between levels, while the `env_physbox` entity can do so by default.
