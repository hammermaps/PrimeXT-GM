# monster_*_dead

Corpses that lie in the map from the start. They can be hit and gibbed, but have no AI.

| Entity | Body | Poses |
| --- | --- | --- |
| `monster_barney_dead` | Barney | On back, On side, On stomach |
| `monster_otis_dead` | Otis | On back, On side, On stomach, Stuffed in Vent, Dead Sitting |
| `monster_barniel_dead` | Barniel | On back, On side, On stomach |
| `monster_kate_dead` | Kate | On back, On side, On stomach |
| `monster_drillsergeant_dead` | Drill Sergeant | On side, On stomach |
| `monster_scientist_dead` | Scientist | On back, On Stomach, Sitting, Table1, Table2, Table3 |
| `monster_cleansuit_scientist_dead` | Cleansuit Scientist | On back, On Stomach, Sitting, Table1, Table2, Table3 |
| `monster_hevsuit_dead` | HEV Suit | On back, Seated, On stomach, On Table |
| `monster_hgrunt_dead` | Human Grunt | On stomach, On side, Seated |
| `monster_human_assassin_dead` | Human Assassin | On side, On back, On stomach |
| `monster_male_assassin_dead` | Male Assassin | On stomach, On side, Seated |
| `monster_human_grunt_ally_dead` | Human Grunt (Ally) | On stomach, On side, Seated, Dead On Back, Dead On Stomach, Head Crabbed, Dead In Canyon |
| `monster_human_torch_ally_dead` | Human Engineer (Ally) | On stomach, On side, Seated |
| `monster_human_medic_ally_dead` | Human Medic (Ally) | On stomach, On side, Seated |
| `monster_skeleton_dead` | Skeleton | On back, Seated, Against Wall, On Stomach |
| `monster_alien_grunt_dead` | Alien Grunt | On Stomach, On Back |
| `monster_alien_slave_dead` | Vortigaunt | On Stomach (OpFor), On Stomach (hands forward), On Side, On Back, On Stomach (hands backward) |
| `monster_alien_controller_dead` | Controller | one |
| `monster_bullchicken_dead` | Bullsquid | one |
| `monster_headcrab_dead` | Headcrab | one |
| `monster_shockroach_dead` | Shock Roach | one |
| `monster_houndeye_dead` | Houndeye | Dead (Opfor houndeye_dead.mdl), On left side, On left side (alt), Backwards on left side, Backwards on right side, On stomach |
| `monster_pitdrone_dead` | Pit Drone | one |
| `monster_shocktrooper_dead` | Shock Trooper | On Stomach, On Back |
| `monster_gonome_dead` | Gonome | On Stomach, On Back, On Side |
| `monster_zombie_dead` | Zombie | On back, On stomach, Seated (slide wall) |
| `monster_zombie_barney_dead` | Zombie Barney | On back, On stomach, Seated (slide wall) |
| `monster_zombie_soldier_dead` | Zombie Soldier | On back, On stomach |
| `monster_generic_dead` | Any model | Name of an animation |

The model of a corpse has to be part of your game or mod. `monster_massassin_dead` is another name of `monster_male_assassin_dead`.

## Properties

- **`Pose`** (`pose`) - Number of the pose. For `monster_generic_dead` it is the name of an animation, its last frame is shown. Without a name **`Death type`** (`frags`) selects the animation
- **`Custom model`** (`model`) - Replaces the usual model
- **`Health`** (`health`) - Empty is 8, large aliens have half of their usual health
- **`Blood`** (`bloodcolor`) - `0` is the usual one, `-1` none, `1` red, `2` yellow, other values are a colour of the palette
- **`Gib model`** (`gibmodel`) - Replaces the usual gibs
- **`Weapon`** (`weapons`) - Weapon of soldiers that is part of the model, it can't be picked up
- **`Head`** (`head`) - Head of soldiers and guards, `-1` is random. For `monster_human_grunt_ally_dead` `-1` is the usual head and `-2` is random
- **`Body`**, **`Skin`** - Like for the living monster
- **`TriggerTarget`**, **`Trigger Condition`** - With `4` the target is triggered when the corpse is gibbed
- **`Animation Sequence (editor)`** - Only for the view in the editor

A skeleton has no blood and can't be destroyed.

## Spawnflags

- **`Don't drop to the floor`** - For bodies that hang or lie on something without a solid shape
- **`Not solid`** - Can't be hit

## Destroyed turrets

`monster_turret_dead`, `monster_miniturret_dead` and `monster_sentry_dead` are turrets that are already destroyed. **`Orientation`** (`orientation`) selects the floor (`0`) or the ceiling (`1`).
