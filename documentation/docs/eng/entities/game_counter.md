# game_counter

Activates the specified object after it has been activated a set number of times.

## Properties

- **`Name`** - Entity name
- **`Target`** - Name of the object to activate
- **`Delay before trigger`** - Time in seconds before activating the object specified by **Target**
- **`KillTarget`** - Name of the object to remove after activation
- **`Master`** - Name of the master controlling activation
- **`Initial Value`** - Initial counter value
- **`Limit value`** - When the number of **game_counter** activations reaches this value, the object specified by "Target" is activated

## Spawnflags

- **`Remove on fire`** - If checked, **game_counter** is removed after the specified number of activations
- **`Reset on fire`** - If checked, the counter is reset to its initial value when the object specified by "Target" is activated
