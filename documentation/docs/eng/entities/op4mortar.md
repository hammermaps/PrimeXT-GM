# op4mortar

Mortar of Opposing Force. It aims at its enemies on its own, or a player turns and fires it.

- **`Fires at`** (`m_iClass`) - 0 fires at players, other values at the enemies of that [class](../npc_classes.md)
- **`Speed of the shells`** (`mortar_velocity`) - Also limits how far it can shoot
- **`Turns to the right / left up to`** (`h_min`, `h_max`) - Degrees, 0 is where the entity points to
- **`Smallest / Greatest distance of a target`** (`mindist`, `maxdist`) - 128 and 2048 if not set
- **`Seconds between shots`** (`firedelay`) - 5 if not set
- **`Template`** (`ent_template`) - See [Entity Templates](../entity_templates.md)

Flags: **`Active`** (1) starts to aim at once. **`Needs a free line of sight`** (16) ignores targets behind walls. **`A player can fire it`** (32): while it is not active, a trigger from a player fires a shell. Any other trigger turns the aiming on or off.

The damage of a shell is the skill value `sk_op4mortar1` to `sk_op4mortar3`.
