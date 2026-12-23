# env_warpball

Entity for displaying the Xen teleportation effect. It consists of a sprite and two dozen beams, and simulates a teleporter from which hostile NPCs emerge.

## Properties

- **`Name`** - Entity name
- **`Target`** - Name of the entity activated when switched on
- **`Parent`** - Name of the entity to attach to
- **`Beam Radius`** - Radius of the beams, in units
- **`Warp target`** - Name of the object where the effect should appear; defaults to the entity itself
- **`Damage delay`** - Delay before damage is dealt

## Spawnflags

- **`Remove on fire`** - Remove after activation
- **`Kill Center`** - Destroy the teleported object

:::info Note
Teleport damage is an invisible sphere with a radius of 300 units that deals 300 HP of damage to all entities except the teleported one.
:::
