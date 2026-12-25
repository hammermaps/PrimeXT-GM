# func_pushable

A brush entity that the player pushes by walking against it and pulls with the Use button. It can also be breakable, with the same properties as `func_breakable`.

## Properties

- **`Hull Size`** - Size of the hull for the collision with the world
- **`Friction`** - 0 to 400, higher values make it slower to push
- **`Buoyancy`** - How well it floats, only for the classic movement
- **`Can be locked`** (`toggleable_push`) - A trigger locks it and unlocks it again. A locked object cannot be pushed or pulled by the player. `On` allows pushing, `Off` locks it. Without this key, a trigger breaks it
- **`Movement`** (`physics`) - 0 is the classic movement: the object always stays upright. 1 is a PhysX body: it tilts, falls over edges, can be stacked, floats and is moved by hits
- **`Density`** (`density`) - Weight of the PhysX body in kg/m^3, default 500. Less than 1000 floats in `func_water`

## Spawnflags

- **`Breakable`** - The object can be broken
- **`Can Hold`** - The player can carry it
- **`Precise Shape`** - Collision with the exact shape instead of a box, only for the classic movement

## Notes for the physics movement

- An origin brush isn't needed, `pxcsg` puts the origin in the middle. Maps that were compiled earlier have to be compiled again.
- The shape is always convex, holes and notches are closed.
- The body floats in `func_water`, not in water brushes of the world.
- Puzzles that need a box to stay upright should keep the classic movement.
- `sv_physics_pushables 1` turns every pushable with an origin brush into a PhysX body, to try it out on a map. The setting isn't saved.

The map `push_test.map` in the example maps shows both kinds.
