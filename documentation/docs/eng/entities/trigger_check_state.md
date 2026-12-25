# trigger_check_state

Activates targets that depend on the state of another entity.

## Properties

- **`Name`** - Entity name
- **`Entity`** (`entity`)
- **`Target`** (`target`) - Activated with `On` or `Off`
- **`Target if off`** (`fire_if_off`)
- **`Target if on`** (`fire_if_on`)
- **`Target if missing`** (`fire_if_absent`) - Activated if the entity does not exist

## Notes

All entities that work as a master have a state. A door that is moving is neither open nor closed and counts as off.
