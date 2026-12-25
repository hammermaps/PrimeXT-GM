# trigger_playerfreeze

Freezes the player until the next activation. A frozen player cannot move but can rotate the camera.

## Properties

- **`Name`** - Entity name
- **`Target`** - Name of the entity to activate
- **`Delay before trigger`** - Time in seconds before the entity is activated
- **`KillTarget`** - Name of the entity to be removed after activation
- **`Action`** (`use_type`) - `-1` releases, `0` toggles, `1` freezes, `2` the trigger type decides: On freezes, Off releases, Toggle changes
