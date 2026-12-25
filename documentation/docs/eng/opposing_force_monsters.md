---
sidebar_position: 30
---

# Monsters of Opposing Force

PrimeXT has the code of these monsters, but not their models and sounds. They come from an installed copy of Opposing Force: copy the files into the game folder.

| Monster | Behavior | Skill values |
| --- | --- | --- |
| `monster_zombie_barney`, `monster_zombie_soldier` | Like `monster_zombie`, with their own health and damage | `zombie_barney_*`, `zombie_soldier_*`: `health`, `dmg_one_slash`, `dmg_both_slash` |
| `monster_gonome` | Throws its guts, runs at its enemy, claws and bites | `gonome_health`, `gonome_dmg_one_slash`, `gonome_dmg_guts`, `gonome_dmg_one_bite`, `gonome_lock_player` |
| `monster_pitdrone` | Shoots up to six spikes, then reloads. Attacks with its claws close up | `pitdrone_health`, `pitdrone_dmg_bite` (both claws), `pitdrone_dmg_whip` (one claw), `pitdrone_dmg_spit` |
| `monster_shockroach` | Leaps like a headcrab. Dies by itself after `shockroach_lifespan` seconds, a value below 0 turns this off | `shockroach_health`, `shockroach_dmg_bite`, `shockroach_lifespan` |
| `monster_shocktrooper` | Like `monster_human_grunt`, with a shock rifle that recharges by itself, and spores instead of grenades | `shocktrooper_health` times `shocktrooper_health_factor`, `shocktrooper_kick`, `shocktrooper_gspeed` (speed of a thrown spore), `shocktrooper_maxcharge` (shots), `shocktrooper_rchgspeed` (seconds for a new shot) |
| `monster_male_assassin` | Like `monster_human_grunt`, but silent and without a helmet. Has a 9mmAR or a sniper rifle | `massassin_health`, `massassin_kick`, `massassin_gspeed`, `762_bullet` (sniper rifle) |
| `monster_assassin_repel` | A male assassin that comes down on a rope when triggered | |
| `monster_alien_voltigore` | Throws balls of lightning that hurt everything near their way, and hits with its claws. Lightning also comes out of it while it dies | `voltigore_health`, `voltigore_dmg_punch`, `voltigore_dmg_beam` (ball), `voltigore_dmg_explode` (while it dies, ten times a second) |
| `monster_alien_babyvoltigore` | Only attacks with its claws and dies like other monsters | `babyvoltigore_health`, `babyvoltigore_dmg_punch` |
| `monster_human_grunt_ally` | Soldier on the side of the player: fights like `monster_human_grunt` and follows like `monster_barney` | `hgrunt_ally_health`, `hgrunt_ally_kick`, `hgrunt_ally_pellets`, `hgrunt_ally_gspeed`, `hgrunt_ally_gren_throw_delay` and `hgrunt_ally_gren_launch_delay` (seconds between grenades), `556_bullet` (M249) |
| `monster_human_torch_ally` | Like the soldier, with a Desert Eagle and a blow torch for scripts. The gas tank on the back explodes when it is hit | `torch_ally_health`, `torch_ally_kick`, `torch_ally_gspeed`, `357_bullet` |
| `monster_human_medic_ally` | Like the soldier, with a pistol. Heals the player and other allies | `medic_ally_health`, `medic_ally_kick`, `medic_ally_gspeed`, `medic_ally_heal` (health it can give in all), `357_bullet` |
| `monster_grunt_ally_repel`, `monster_torch_ally_repel`, `monster_medic_ally_repel` | The same soldiers, coming down on a rope when triggered | |
| `monster_pitworm_up`, `monster_pitworm` | Stays in its pit, sweeps a beam from its eye and hits with its claws. Only the eye can be hurt, which makes it flinch | `pitworm_health` (damage until it flinches), `pitworm_dmg_swipe`, `pitworm_dmg_beam` |
| `monster_geneworm` | The last enemy: see [Gene Worm](#gene-worm) | `geneworm_health` (damage for one wound), `geneworm_dmg_spit`, `geneworm_dmg_hit` |
| `monster_otis` | Like `monster_barney`, with a Desert Eagle (`weapon_eagle` when dropped) and without vest and helmet. `head` 0 or 1, `bodystate` 0 in the holster, 1 drawn, 2 donut, -1 random | `otis_health` (0: as Barney), `357_bullet` |
| `monster_recruit`, `monster_drillsergeant` | Talk like other allies, have no weapon, can't follow and take cover in a fight | `barney_health` |
| `monster_cleansuit_scientist`, `monster_sitting_cleansuit_scientist` | Like the scientists, but they don't heal | `cleansuit_scientist_health` (0: as the scientist) |
| `monster_op4loader` | Plays sequences and can't be damaged | |
| `monster_blkop_apache` | Like `monster_apache`, on the side of the Black Ops | `apache_health` |

- With `gonome_lock_player` 1, a player can't move while the gonome bites. The default is 0.
- The key `initammo` of the pit drone is the number of spikes at the start, 1 to 6. With 0 it has six, with -1 it never has any.
- A shock roach becomes the `weapon_shockrifle` of a player who has none, when it leaps at the player or the player uses it. It can't be killed in its first two seconds.
- A shock trooper drops its rifle as a live `monster_shockroach`. The spawnflag "Don't drop the shock roach" turns this off.
- The key `weapons` of the male assassin adds up 1 (9mmAR), 2 (hand grenades), 4 (grenade launcher) and 8 (sniper rifle). The key `head` is 0 (white), 1 (black), 2 (goggles) or -1 (0 or 1 at random), also for `monster_assassin_repel`.
- With `blackops_classify` male assassins, their corpses and `monster_human_assassin` are of the class of the black ops, see [Game Features File](game_features.md).
- Gonomes, pit drones and voltigores eat dead bodies. This heals them if `monsters_eat_for_health` is on, see [Game Features File](game_features.md).
- [env_blowercannon](entities/env_blowercannon.md) can fire `gonomeguts`, `pitdronespike`, `charged_bolt` and `env_genewormcloud`.
- Sounds and effects have names, see [Sound Scripts](sound_scripts.md) and [Visuals](visuals.md).

## Pit worm

- The map places it in its pit. `info_target` entities named `pw_tleveldead`, `pw_tlevel1`, `pw_tlevel2` and `pw_tlevel3` give the heights it moves between: it goes to the level on which its enemy stands.
- It can't die by damage. Triggering it (use with "off" or "toggle") lets it die and sink.
- `info_pitworm_steam_lock` keeps it below the highest level for good.
- `pitworm_gibshooter` throws one piece in the direction of its angles with the speed `m_flVelocity`.

## Gene worm

- It is invisible until the map triggers it.
- A laser (`env_laser`) named `left_eye_laser` blinds its left eye, `right_eye_laser` its right eye. Blind on both, it opens its orifice for 20 seconds. Then weapons can hurt it there. After that it sends a shock trooper and sees again.
- With four wounds it dies. It fires `GeneWormDead`, and after 15 seconds moves the player with the `trigger_teleport` named `GeneWormTeleport`.
- Its blows switch `trigger_geneworm_hit` entities named `GeneWormLeftSlash`, `GeneWormCenterSlash` and `GeneWormRightSlash` on and off. When it gets angry it fires `GeneWormWallHit`.
- The maps of Opposing Force use `func_tank_of`, `func_tanklaser_of`, `func_tankrocket_of`, `func_tankmortar_of` and `func_tankcontrols_of`. They are the same as the classes without `_of`.

## Allied soldiers

- Up to six of them follow the player at the same time. Use makes one follow or stop. The keys `followage_policy`, `UseSentence`, `UnUseSentence`, `RefusalSentence`, `SpeakAs` and `master` work as for `monster_barney`.
- They become enemies when the player shoots them on purpose, like guards do.
- They don't shoot while the player or an ally is in the way, and throw no grenades near them.
- `weapons` of the soldier adds up 1 (9mmAR), 2 (hand grenades), 4 (grenade launcher), 8 (shotgun) and 16 (M249); 0 is unarmed. Its `head` is 0 to 7, -1 (chosen by the weapon) or -2 (random).
- `weapons` of the torch soldier adds up 1 (Desert Eagle), 2 (blow torch in the hand) and 4 (hand grenades). Its flame burns in the animations that have the events for it, for example `pull_torch_wgun` and `cut_door_nogun` in a `scripted_sequence`.
- `weapons` of the medic adds up 1 (Desert Eagle), 2 (9mm handgun), 4 (needle only) and 8 (hand grenades). Its `head` is 0 (white), 1 (black) or -1 (random).
- Use on a medic while the player is hurt starts the healing. Allies, guards and scientists with half of their health or less call a medic within 1024 units. Both end when the medicine of the medic is used up.
- With `medic_drop_healthkit` a dead medic drops a health kit, see [Game Features File](game_features.md).
- All soldiers on ropes, also `monster_grunt_repel` and `monster_assassin_repel`, take the keys of the soldier (`weapons`, `netname`, `health`, `model`, trigger keys and so on). `gruntname` becomes the `targetname` of the soldier.
