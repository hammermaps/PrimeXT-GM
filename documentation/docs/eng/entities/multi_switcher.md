# multi_switcher

A target switcher that can also choose a target at random.

## Properties

- **`Name`** - Entity name
- **`Target`** - Name of the entity to activate
- **`Master`** - Master name required for activation
- **`Delay`** - Target cycling speed in automatic mode
- **`Mode`** - Target cycling mode in automatic mode (0 — forward, 1 — backward, 2 — random)

## Spawnflags

- **`Start On`** - Initially on

## Notes

- Since ordinary activations must pass through the switcher to the selected target, the switcher itself responds only to the **`<`** and **`>`** prefixes, which control it during gameplay.
- The **`<`** prefix with no value turns the switcher on if it has spawnflag SF_SWITCHER_START_ON and is currently off. If that spawnflag is not set, each subsequent activation with **`<`** and no value performs one step of the automatic mode set in the mode field: mode **0** selects the next target, mode **1** the previous target, and mode **2** a random target. The selected target is not activated. Activation with **`<`** and a value immediately selects the target with the matching index.
- Activation with **`>`** resets the current target to the first and disables automatic cycling for a switcher with spawnflag SF_SWITCHER_START_ON. Turn it on again with **`<`** and no value, as described above.
- All other activations are passed unchanged to the currently selected target.
