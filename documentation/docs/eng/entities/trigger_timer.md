# trigger_timer

Activates its target again and again after random times.

## Properties

- **`Name`** - Entity name
- **`Target`** (`target`)
- **`Minimum delay`** (`min_delay`)
- **`Maximum delay`** (`max_delay`)
- **`Limit`** (`trigger_number`) - Stops after this number of times, 0 for no limit
- **`Target at the limit`** (`trigger_on_limit`)

## Spawnflags

- **`Start on`** - Starts with the map
- **`No first delay`** - Activates the target immediately when it is switched on
- **`Forward activator`** - The activator is the one who switched it on, otherwise it is the timer
- **`Fixed delays`** - The delays stay the same after loading a saved game
- **`Keep the counter`** - Does not begin to count again when it is switched on again

## Notes

The trigger types `On`, `Off` and `Toggle` switch it. It can be used as a master.
