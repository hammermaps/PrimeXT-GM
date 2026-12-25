# multi_sequence

Activates targets one after another. It is a [multi_trigger](multi_trigger.md) whose delays are the time after the target before, so a change does not move the others.

## Properties

- **`Name`** - Entity name
- **`Master`** (`master`)
- **`Delay of all targets`** (`delay`)
- **`Target 1`** (`target1`) and the following
- **`Delay 1`** (`delay1`) and the following - Time after the target before in seconds

## Spawnflags

- **`Multithreaded`** - Can be activated again while it runs
- **`Loop`** - Starts again after the last target
- **`Kill after fire`** - Works only once
- **`Start On`** - Starts with the map

## Notes

A delay can have a suffix that sets the trigger type: `1.5#off`, `#on`, `#toggle`, `#kill` removes the target, `#forward` passes on the received type and `#reverse` turns it around. This works in [multi_manager](multi_manager.md) as well. Up to 64 targets are possible.
