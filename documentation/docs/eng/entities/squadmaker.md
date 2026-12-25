<!-- generated from primext.fgd by scripts/fgd_docs.py, do not edit: write a page by hand instead -->

# squadmaker

Monster Maker (name of Sven Co-op) (a point entity).

## Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `ent_template` | string | Template of the monsters (templates/entities.json) |  |
| `target` | string | Target On Release |  |
| `target_activator` | choices | Activator of the target: -1 = None, 0 = This entity, 2 = The monster, 3 = Activator of this entity | 0 |
| `monstertype` | string | Monster Type |  |
| `netname` | string | Childrens' Name |  |
| `monstercount` | integer | Number of Monsters | -1 |
| `delay` | string | Frequency | 5 |
| `delay_after_blocked` | string | Delay after blocked. Seconds until the next attempt if the place was taken |  |
| `m_imaxlivechildren` | integer | Max live children | 5 |
| `spawnorigin` | string | Place. Position, entity or calc_position. @name chooses one of the free entities with that name |  |
| `face_position` | string | Look at. Position or entity, *player is the nearest player |  |
| `yawdeviation` | integer | Random turn (degrees) | 0 |
| `make_blocker_move_away` | choices | Monster at the place: 0 = Stays, 1 = Walks away, 2 = Runs away | 0 |
| `warpball` | string | Teleport effect. Template of templates/warpball.json or an env_warpball |  |
| `impulse` | choices | Place of the effect: -1 = Origin of the monster, 0 = As in the template, 1 = Center of the monster | 0 |
| `spawndelay` | string | Delay between effect and monster. Empty is that of the template, -1 is none |  |
| `new_model` | studio | Model of the monsters |  |
| `health` | integer | Health of the monsters | 0 |
| `body` | integer | Body of the monsters | 0 |
| `skin` | integer | Skin of the monsters | 0 |
| `weapons` | integer | Weapons of the monsters | 0 |
| `classify` | choices | Class of the monsters: 0 = Default, 3 = Scientist, 11 = Barney, 4 = Human Military, 1 = Machine, 5 = Alien Military, 6 = Alien Passive, 7 = Other Alien, 8 = Headcrab, 9 = Bullsquid, 14 = Faction A, 15 = Faction B, 16 = Faction C, 17 = Race X Predator, 18 = Race X Shock, 19 = Player Ally Military, 20 = Human Blackops | 0 |
| `respawn_as_playerally` | choices | Player allies: 0 = No, 1 = Yes | 0 |
| `change_rendermode` | choices | Render mode of the monstermaker: 0 = Not for the monsters, 1 = Also for the monsters | 0 |
| `gag` | choices | Gag: 0 = No, 1 = Yes | 0 |
| `trigger_target` | string | Trigger target of the monsters |  |
| `trigger_condition` | choices | Trigger condition of the monsters: 0 = No Trigger, 1 = See Player, Mad at Player, 2 = Take Damage, 3 = 50% Health Remaining, 4 = Death, 7 = Hear World, 8 = Hear Player, 9 = Hear Combat, 10 = See Player Unconditional, 11 = See Player, Not In Combat | 0 |
| `trigger_alt_condition` | choices | Second trigger condition of the monsters: 0 = No Trigger, 1 = See Player, Mad at Player, 2 = Take Damage, 3 = 50% Health Remaining, 4 = Death, 7 = Hear World, 8 = Hear Player, 9 = Hear Combat, 10 = See Player Unconditional, 11 = See Player, Not In Combat | 0 |
| `trigger_on_death` | target_destination | Monsters fire on death |  |
| `trigger_on_death_notice` | target_destination | Fire when a monster has died. Fired by the monstermaker |  |

## Spawnflags

| Flag | Meaning |
| --- | --- |
| 1 | Start ON |
| 4 | Cyclic |
| 8 | MonsterClip |
| 16 | Prisoner |
| 32 | Check the size of the monster |
| 64 | Cyclic: remember blocked ones |
| 256 | Pre-Disaster |
| 1024 | Don't drop weapon |
| 4096 | Face player |
| 8192 | Wait until provoked |
| 16384 | Don't check below |
| 32768 | Special flag of the monster |
| 65536 | Nonsolid corpse |
| 524288 | Ignore player push |
| 1048576 | Act out of PVS |

## Common keys

It also has the keys of [Targetname](common_keys.md#targetname), [Parent](common_keys.md#parent), [Reflection](common_keys.md#reflection), [Angles](common_keys.md#angles).
