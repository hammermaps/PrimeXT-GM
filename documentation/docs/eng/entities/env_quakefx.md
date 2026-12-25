# env_quakefx

Shows one of the particle effects of Quake when it is triggered.

## Properties

- **`Position`** (`message`) - [map value](../map_values.md), the entity itself if it is empty
- **`Effect`** (`impulse`) - Tar explosion, lava splash, teleport, explosion, implosion or particle burst
- **`Color of the burst`** (`frags`) - Number in the palette of Quake
- **`Radius`** (`armortype`), **`Duration`** (`health`) - Only for burst and implosion
- **`Tracers`** (`armorvalue`) - Only for the implosion

## Spawnflags

- **`Repeatable`** - Without it the entity is removed after the first use
