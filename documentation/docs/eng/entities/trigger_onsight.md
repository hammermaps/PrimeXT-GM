# trigger_onsight

A trigger that fires when an NPC “looks” at it.

## Properties

- **`Name`** - Entity name
- **`Parent`** - Name of the entity this object will be attached to
- **`Master`** - Master name required for activation
- **`Looking Entity`** - Name of the entity looking at trigger_onsight. Leave empty to respond to the player, or enter the keyword **player**.
- **`Entity/classname to Look at`** - Name of the entity to look at instead of trigger_onsight
- **`Fire when Seen`** - Fires when the looking entity and trigger_onsight are facing each other
- **`Fire when no Longer seen`** - Fires when they are no longer facing each other, after they were facing each other
- **`Fire on/off`** - Fires with USE_ON when they face each other and USE_OFF when they turn away
- **`Distance`** - Minimum distance between entities at which visibility checking starts. 0 disables the distance check
- **`Field of view`** - Viewing angle at which the trigger and entity can see each other. Use -1 for monsters.

## Spawnflags

- **`No LOS check`** - Ignore obstructions between the trigger and the entity looking at it
- **`See thru glass`** - Ignore glass when checking for obstructions between the trigger and the entity looking at it
