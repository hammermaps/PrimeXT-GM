# env_local

A logic entity that can turn on and off with a delay. Other entities can read its state. It can also activate and deactivate objects after a delay.

## Properties

- **`Name`** - Entity name
- **`Target`** - Name of the object to activate
- **`Delay Before TURN ON`** - Delay before turning on, in seconds
- **`Delay Before TURN OFF`** - Delay before turning off, in seconds
- **`Value to transmit`** - Preset value to pass to another object when it is activated or deactivated

## Spawnflags

- **`Start On`** - Starts enabled
- **`Remove on fire`** - Removes the entity after activation

## Notes

- The object activates or deactivates its target after the specified delay.
- It can be used as a master for other objects.
- It can provide state to [multi_watcher](./multi_watcher).
- The object can be controlled in any state and turned on or off from any state. To force the ON state (with Turn On), use the **`<`** prefix and value **`1`**. To force the OFF state (with Turn OFF), use the **`<`** prefix and value **`0`**. All other combinations use the usual **`+`** or **`-`** prefixes, or no prefix; in that case, the entity toggles state on each activation.
