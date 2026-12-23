# multi_manager

This entity can activate 1 to 16 other entities after specified delays. To use it, turn off "SmartEdit", click "Add", and enter the entity name as the "Key" and its activation time as the "Value". Repeat for each entity.

## Properties

- **`Name`** - Entity name
- **`Master`** - Master name required for activation
- **`Delay`** - Time before activation

## Spawnflags

- **`Multithreaded`** - Allows multi_manager to be started again while it is already running
- **`Loop`** - Loops
- **`Kill after fire`** - Remove after activation
- **`Start On`** - Initially on
