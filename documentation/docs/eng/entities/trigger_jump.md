# trigger_jump

Throws players and objects to a position.

## Properties

- **`Name`** - Entity name
- **`Only for this name or class`** (`netname`) - Throws nothing else, the spawnflags are ignored
- **`Destination`** (`target`) - Entity or position, see [Values in map logic](../map_values.md)
- **`Height`** (`height`) - Height of the flight above the start, 0 for automatic
- **`Target`** (`trigger_on_jump`) - Activated by each jump
- **`Master`** (`master`)

## Spawnflags

- **`Monsters`** - Also throws monsters
- **`No Clients`** - Does not throw players
- **`Pushables`** - Also throws pushable objects
- **`All Physics`** - Also throws physics objects

## Notes

Also works with objects of the physics engine. It has no sound until the [sound scripts](../sound_scripts.md) `TriggerJump.Self` and `TriggerJump.Other` are set.
