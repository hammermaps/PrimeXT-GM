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

- With `gonome_lock_player` 1, a player can't move while the gonome bites. The default is 0.
- The key `initammo` of the pit drone is the number of spikes at the start, 1 to 6. With 0 it has six, with -1 it never has any.
- A shock roach becomes the `weapon_shockrifle` of a player who has none, when it leaps at the player or the player uses it. It can't be killed in its first two seconds.
- A shock trooper drops its rifle as a live `monster_shockroach`. The spawnflag "Don't drop the shock roach" turns this off.
- The key `weapons` of the male assassin adds up 1 (9mmAR), 2 (hand grenades), 4 (grenade launcher) and 8 (sniper rifle). The key `head` is 0 (white), 1 (black), 2 (goggles) or -1 (0 or 1 at random), also for `monster_assassin_repel`.
- With `blackops_classify` male assassins, their corpses and `monster_human_assassin` are of the class of the black ops, see [Game Features File](game_features.md).
- Gonomes, pit drones and voltigores eat dead bodies. This heals them if `monsters_eat_for_health` is on, see [Game Features File](game_features.md).
- [env_blowercannon](entities/env_blowercannon.md) can fire `gonomeguts`, `pitdronespike` and `charged_bolt`.
- Sounds and effects have names, see [Sound Scripts](sound_scripts.md) and [Visuals](visuals.md).
