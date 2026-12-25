# gibshooter

When activated, this entity scatters chunks of flesh.

:::info Note
Gibs close to a player are PhysX bodies: they tumble, slide off edges, float and can be kicked, but they block nobody. `sv_physics_gibs` is the largest number at once (default 48, 0 uses the classic movement). Further gibs move the classic way.

Up to 16 pieces of a broken object near a player count as such gibs, the other pieces stay an effect of the client.

Lying ammunition, weapons and weapon boxes are PhysX bodies too: explosions and players push them. They are picked up as usual. `sv_physics_items 0` turns this off; multiplayer games keep the classic items.

Ejected shells and cartridge cases of players and monsters are bodies as well, at most `sv_physics_shells` at once (default 32, 0 shows them as an effect of the client; multiplayer games always do). The source of the sparks after an explosion (`spark_shower`) bounces as a body while `sv_physics_gibs` is not 0; the sparks themselves are particles of the client.
:::

## Properties

- **`Name`** - Entity name
- **`Pitch Yaw Roll`** - Entity angles
- **`Parent`** - Name of the entity to attach to
- **`Number of Gibs`** - Number of bones and chunks
- **`Delay between shots`** - Time in seconds before the next chunk is ejected. 0 is 0.1 seconds, -1 shoots all at once
- **`Gib Velocity`** - Initial velocity of each gib. A number or the name of an entity with a number
- **`Shoot from`** (`m_iszPosition`) - Position as [map value](../map_values.md), this entity if empty
- **`Shoot to`** (`m_iszVelocity`) - Direction or velocity as [map value](../map_values.md), the angles of this entity if empty. `Gib Velocity` is a factor then
- **`Course Variance`** - How far the flying chunks deviate sideways from a straight path
- **`Gib Life`** - Time in seconds that ejected chunks remain on the ground
- **`Gib Name`** - Name assigned to each gib
- **`Target for Gib`** - Target called when each gib spawns; the gib itself is the target's activator.
- **`Blood color`** - Gib blood color. Red blood is number 247; yellow blood is number 195.

## Spawnflags

- **`Repeatable`** - If checked, the entity can be activated multiple times
- **`Fade in the air`** - Gibs disappear after their life time, even if they still fly
- **`Start at once`** - Shoots together with the trigger, not in the next frame. Important if the position belongs to an entity that disappears
