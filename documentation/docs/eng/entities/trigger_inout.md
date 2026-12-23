# trigger_inout

A brush entity that triggers twice: it activates **`Fire on entering`** when an entity enters the trigger area and **`Fire on leaving`** when it leaves.

## Properties

- **`Name`** - Entity name
- **`Parent`** - Name of the entity this object will be attached to
- **`Filter`** - Filter to activate only entities of a specified class (classname) or name (targetname)
- **`Fire on entering`** - Activates a target when an entity enters the trigger
- **`Fire on leaving`** - Activates a target when an entity leaves the trigger
- **`Fire on/off`** - Activates a target when an entity enters and leaves the trigger area
- **`Master`** - Master name required for activation

## Spawnflags

- **`Monsters`** - Allows the trigger to respond to NPCs
- **`No Clients`** - Prevents the trigger from responding to players
- **`Pushables`** - Allows the trigger to respond to func_pushable
- **`Check Angles`** - The trigger fires if its angles and the entity's angles point approximately in the same YAW direction
- **`All Physics`** - Reduces bounce speed to the minimum specified in **`Minimum Speed`**

:::info Note
If you remove **trigger_inout** from the map, it activates **`Fire on leaving`** and **`Fire on/off`** before removal.
:::
