# trigger_relay

This trigger can activate the object specified by **`Target`**, depending on whether it is on or off.

## Properties

- **`Name`** - Entity name
- **`Target`** - Name of the entity to activate
- **`Delay before trigger`** - Time in seconds before the entity is activated
- **`KillTarget`** - Name of the entity to be removed after activation
- **`Master`** - Master name required for activation
- **`Target If Blocked`** - Target to activate if the entity is blocked by its master
- **`Trigger state`** - Toggle state that determines how the trigger activates entities
- **`Send Value`** - Allows overriding the value after the period in the entity activation field (deprecated).

## Spawnflags

- **`Remove on fire`** - Removes the trigger after activation
- **`Pass on the activator`** - The targets get the activator of the relay instead of the relay
- **`Pass the caller as activator`** - The targets get the entity that fired the relay
