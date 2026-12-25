# trigger_configure_monster

Changes a living monster when activated. Keys that are 0 or empty change nothing.

- **`Affected monster`** (`target`) - All monsters with this name
- **`Prisoner`**, **`Gag`**, **`Monster clip`**, **`Pre-Disaster`**, **`No weapon drop`** - 1 sets the flag, -1 clears it
- **`Class`** (`classify`) - Class for the relationships, -2 is the default of the monster
- **`Color of the blood`** (`bloodcolor`) - -1 is no blood
- **`Trigger condition`** - -1 removes it
- **`Trigger target`** - `null` removes it
- **`Provoked`** (`provoked_state`) - Allies: 1 lets them attack the player, -1 lets them forget it
- **`Use sentence`**, **`Un-use sentence`**, **`Refusal sentence`** - Allies

To change models, visibility or bone controllers use `env_customize`. The keys `act_out_of_pvs`, `soundmask`, `prisonerto`, `freeroam`, `size_for_grapple`, `gib_policy`, `ignoredby`, `TriggerAltCondition`, `tolerance` and `ignore_push_flag` of halflife-featureful aren't supported yet.
