# trigger_random

Activates one of its targets by chance, either when it is activated or by itself after random times.

## Properties

- **`Name`** - Entity name
- **`Target 1`** (`target1`) to **`Target 16`** (`target16`)
- **`Number of targets`** (`target_count`) - Only needed if the last targets are empty, which means that nothing happens
- **`First target`** (`first_target`) - Number of the target that is used first, 0 for a random one
- **`Minimum delay`** (`min_delay`) - Only with `Timed`
- **`Maximum delay`** (`max_delay`) - Only with `Timed`
- **`Limit`** (`trigger_number`) - Only with `Timed`: stops after this number of targets, 0 for no limit
- **`Target at the limit`** (`trigger_on_limit`)
- **`Target after the last one`** (`trigger_on_exhaust`) - Only with `Unique`: activated when all targets have been used

## Spawnflags

- **`Start on`** - Only with `Timed`
- **`Only one target`** - Only with `Timed`: stops after each target
- **`Reusable`** - Only with `Unique`: starts again when all targets have been used
- **`Timed`** - Activates targets by itself until it is switched off
- **`Unique`** - Uses each target only once
- **`No repetition`** - Does not use the same target twice in a row
- **`Fixed order`** - The order stays the same after loading a saved game
- **`Fixed delays`** - The delays stay the same after loading a saved game

## Notes

With `Timed` the trigger types `On`, `Off` and `Toggle` switch it, and it can be used as a master. The names `trigger_random_time` and `trigger_random_unique` of Sven Co-op work as well.
