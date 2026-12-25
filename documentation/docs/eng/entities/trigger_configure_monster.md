# trigger_configure_monster

Changes a living monster when activated. Keys that are 0 or empty change nothing.

- **`Affected monster`** (`target`) - All monsters with this name
- **`Prisoner`**, **`Gag`**, **`Monster clip`**, **`Pre-Disaster`**, **`No weapon drop`** - 1 sets the flag, -1 clears it
- **`Class`** (`classify`) - Class for the relationships, -2 is the default of the monster
- **`Color of the blood`** (`bloodcolor`) - -1 is no blood
- **`Trigger condition`** - -1 removes it
- **`Trigger target`** - `null` removes it
- **`Provoked`** (`provoked_state`) - Allies: 1 lets them attack the player, -1 lets them forget it
- **`Act out of PVS`** (`act_out_of_pvs`), **`Ignore player push`** (`ignore_push_flag`) - 1 sets the flag, -1 clears it
- **`TriggerAltCondition`**, **`prisonerto`**, **`ignoredby`**, **`gib_policy`** - Values as in [Keys of Monsters](../monster_keys.md), -1 removes them
- **`soundmask`** - -1 hears nothing, -2 is the usual value
- **`Use sentence`**, **`Un-use sentence`**, **`Refusal sentence`** - Allies

To change models, visibility or bone controllers use `env_customize`. The keys `freeroam`, `size_for_grapple` and `tolerance` of halflife-featureful aren't supported yet.
