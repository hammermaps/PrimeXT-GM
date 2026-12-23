# physboxmaker

Combines **func_physbox** and **monstermaker**, with settings from both entities. It can generate physics objects.

## Properties

- **`Name`** - Entity name
- **`Reflection`** - Entity reflection type in mirrors
- **`Render FX`** - Visual effect type for the brush
- **`Render Mode`** - Texture display mode
- **`FX Amount`** - Opacity level (0 - transparent, 255 - opaque)
- **`FX Color`** - Brush color (depends on the selected Render Mode)
- **`Topcolor & Bottomcolor`** - Top and bottom palette colors
- **`Pitch Yaw Roll`** - Entity rotation angles
- **`ZHLT Lightflags`** - Lighting flags for the map compiler
- **`Light Origin Target`** - Light direction source
- **`Invisible`** - Toggle brush visibility
- **`Non Solid`** - Toggle brush collision
- **`Target on break`** - Target name activated when the entity breaks
- **`Density`** - Physics object density in kg/m^3
- **`Spawn On Break`** - Object to spawn when the physics object breaks
- **`Explode Magnitude`** - Explosion magnitude when the physics object breaks; 0 disables the explosion
- **`Strength`** - Entity health
- **`Material type`** - Entity material type
- **`Gib model`** - Path to a custom debris model used when the entity breaks
- **`Number of Physboxes`** - Maximum number of physics objects this entity can produce before it is removed from the map
- **`Max Live Physboxes`** - Maximum number of entity boxes it can produce at once

## Spawnflags

- **`Start On`** - Initially on
- **`Cyclic`** - Each activation creates another object; otherwise, activation toggles object production
- **`Breakable`** - The produced physics object can be broken
- **`Crowbar`** - The produced physics object can be broken with a crowbar
- **`Holdable`** - The produced physics object can be picked up
