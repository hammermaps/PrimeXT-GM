# env_warpball_templated

Plays a teleport effect of `templates/warpball.json`, see [Teleport Effects](../warpballs.md).

## Properties

- **`Template`** (`warpball_template`) - Name of a template or of a list of templates, for example `auto`
- **`Monster the effect belongs to`** (`simulated_classname`) - Class for lists that choose by class. Empty uses the `default` of the list
- **`Place`** (`warp_target`) - Position or name of an entity, empty is this entity. Everything in [Map Values](../map_values.md) that has a position can be used
- **`Target`**, **`Damage Delay`** - Fired after this delay
- **Spawnflags** - `Remove On fire` and `Kill Center` as in [env_warpball](env_warpball.md)
