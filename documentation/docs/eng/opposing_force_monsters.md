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

- With `gonome_lock_player` 1, a player can't move while the gonome bites. The default is 0.
- The key `initammo` of the pit drone is the number of spikes at the start, 1 to 6. With 0 it has six, with -1 it never has any.
- A shock roach becomes the `weapon_shockrifle` of a player who has none, when it leaps at the player or the player uses it. It can't be killed in its first two seconds.
- Gonomes and pit drones eat dead bodies. This heals them if `monsters_eat_for_health` is on, see [Game Features File](game_features.md).
- [env_blowercannon](entities/env_blowercannon.md) can fire `gonomeguts` and `pitdronespike`.
- Sounds and effects have names, see [Sound Scripts](sound_scripts.md) and [Visuals](visuals.md).
