# trigger_entity_iterator

Activates its target once for each entity with a name or class. The entity is the activator.

## Properties

- **`Name`** - Entity name
- **`Name`** (`name_filter`)
- **`Class name`** (`classname_filter`) - If both are set, both must fit
- **`Alive`** (`status_filter`) - `0` All, `1` Only living, `2` Only dead
- **`Target`** (`target`)
- **`Trigger type`** (`triggerstate`) - `0` Off, `1` On, `2` Toggle
- **`Target at the end`** (`trigger_after_run`) - Activated once afterwards with the original activator
- **`Runs`** (`maximum_runs`) - Removes itself after this number of activations, 0 for no limit
