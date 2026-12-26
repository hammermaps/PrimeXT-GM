# env_particle

A particle emitter whose behavior is described in an external **.aur** file.

## Properties

- **`Name`** - Entity name
- **`Particle file`** - Path to the particle system description file
- **`Attachment point`** - Attachment point number (1-4)
- **`Parent`** - Name of the entity this emitter is attached to

## Spawnflags

- **`Start On`** - Starts the emitter as soon as it appears on the map

## Particle files

The game comes with `particles/fire_soft.aur` (flames) and `particles/smoke_soft.aur` (a column of smoke). Both need no sprites: their shapes are computed by the shader.

A particle type of an `.aur` file takes these keys besides the classic ones:

| Key | Value |
|---|---|
| `shape` | `smoke` or `fire`; the type needs no `sprite` then |
| `soft` | distance in units over which a particle fades where it meets a wall or floor, instead of being cut off |
| `lit` | `1`: the particle gets the light of the map and of dynamic lights |

A type with a `sprite` can use `soft` and `lit` too. Positive `gravity` lets particles rise.
