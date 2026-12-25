# multi_trigger

Activates several targets, each after its own time. It does the same as [multi_manager](multi_manager.md), but the targets have numbered keys, so that editors can show the connections.

## Properties

- **`Name`** - Entity name
- **`Master`** (`master`)
- **`Delay of all targets`** (`delay`)
- **`Target 1`** (`target1`) and the following
- **`Delay 1`** (`delay1`) and the following - Time after the activation in seconds

## Spawnflags

- **`Multithreaded`** - Can be activated again while it runs
- **`Loop`** - Starts again after the last target
- **`Kill after fire`** - Works only once
- **`Start On`** - Starts with the map
- **`Instant`** - Targets without delay are fired in the same frame

## Notes

A delay can have a suffix that sets the trigger type: `1.5#off`, `#on`, `#toggle`, `#kill` removes the target, `#forward` passes on the received type and `#reverse` turns it around. This works in [multi_manager](multi_manager.md) as well. Up to 64 targets are possible.
