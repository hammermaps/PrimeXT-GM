# trigger_bounce

A brush entity that sets bounce behavior for standard objects using Half-Life physics.

## Properties

- **`Name`**  - Entity name
- **`Target`** - Name of the object to activate
- **`Delay before trigger`**  - Time in seconds before the object is activated
- **`KillTarget`** - Name of the object to destroy after activation
- **`Parent`** - Name of the entity to attach to
- **`Filter`**  - Filter to activate only objects of a specific class (classname) or name (targetname)
- **`Master`**  - Name of the master to activate
- **`Message`**  - Message or sound associated with the trigger (inherited from the base trigger)
- **`Triggered only by entity`**  - Filter to activate only objects of a specific class (classname) or name (targetname)
- **`Pitch Yaw Roll`** - Rotation angles
- **`Factor (0=stop, 1=perfect bounce)`**  - Bounce factor:
0 — stop
1 — full bounce
- **`Minimum Speed`**  - Minimum bounce speed

## Spawnflags

- **`Monsters`** - Allow the trigger to affect NPCs
- **`No Clients`** - Prevent the trigger from affecting the player
- **`Pushables`** - Allow the trigger to affect func_pushable
- **`Check Angles`** - The trigger fires if the trigger's and object's angles point roughly in the same YAW direction
- **`All Physics`** - Allows physics objects (rigid bodies) to trigger the entity (same flag bit as **`Decrease Speed`**)
- **`Decrease Speed`** - Reduces the bounce speed by the **`Minimum Speed`** value (same flag bit as **`All Physics`**)

:::info Note
By default the entity affects only the player, func_pushable, and projectiles such as rockets, grenades, and snarks; enable **`All Physics`** to also affect physics rigid bodies.
:::
