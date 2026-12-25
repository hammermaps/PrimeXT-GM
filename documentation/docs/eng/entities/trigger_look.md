# trigger_look

Activates its target when a player inside looks at an entity for some time.

## Properties

- **`Name`** - Entity name
- **`Look at`** (`netname`) - Name of the entity
- **`Time`** (`look_time`) - Seconds the player must look at it without a break
- **`Accuracy`** (`field_of_view`) - 1 straight at it, 0 in a half circle, -1 in all directions
- **`Target`** (`target`)
- **`Delay`** (`delay`)
- **`Kill target`** (`killtarget`)
- **`Master`** (`master`)

## Spawnflags

- **`Only once`** - Removes itself afterwards

## Notes

Walls between the player and the entity do not matter.
