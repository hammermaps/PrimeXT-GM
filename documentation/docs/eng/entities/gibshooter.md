# gibshooter

When activated, this entity scatters chunks of flesh.

:::info Note
Gibs close to a player are PhysX bodies: they tumble, slide off edges, float and can be kicked, but they block nobody. `sv_physics_gibs` is the largest number at once (default 48, 0 uses the classic movement). Further gibs move the classic way.
:::

## Properties

- **`Name`** - Entity name
- **`Pitch Yaw Roll`** - Entity angles
- **`Parent`** - Name of the entity to attach to
- **`Number of Gibs`** - Number of bones and chunks
- **`Delay between shots`** - Time in seconds before the next chunk is ejected
- **`Gib Velocity`** - Initial velocity of each gib
- **`Course Variance`** - How far the flying chunks deviate sideways from a straight path
- **`Gib Life`** - Time in seconds that ejected chunks remain on the ground
- **`Gib Name`** - Name assigned to each gib
- **`Target for Gib`** - Target called when each gib spawns; the gib itself is the target's activator.
- **`Blood color`** - Gib blood color. Red blood is number 247; yellow blood is number 195.

## Spawnflags

- **`Repeatable`** - If checked, the entity can be activated multiple times
