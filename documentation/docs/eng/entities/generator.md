# generator

Generates a specified number of target activation pulses. The number of activations can be changed dynamically during gameplay.

## Properties

- **`Name`** - Entity name
- **`Target`** - Name of the entity to activate
- **`Max Number of Impulses`** - Maximum number of pulses the generator can produce (including randomization) before it turns off (0 means unlimited).
- **`Mode`** - Operating mode (0 - normal, 1 - random, 2 - random with a slowdown in generation, simulating a "slot machine")
- **`Delay`** - Delay between activations

## Spawnflags

- **`Start On`** - Starts enabled

## Notes

- **`Max Number of Impulses`** is required for random modes. If omitted, the entity generates a value between 100 and 200 automatically.
- In operating mode 2, the **`Delay`** setting is ignored.
- An activation with the `<` prefix and a value sets a new **`Max Number of Impulses`**.
- An activation with the `>` prefix resets the current pulse counter to zero.
- An activation with both prefixes above does not change the generator's state.
- An activation with the `<` prefix and a value is used by **func_clock** to convert the number of hours into the number of target activations.
