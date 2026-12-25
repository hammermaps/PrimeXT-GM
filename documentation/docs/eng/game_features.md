---
sidebar_position: 18
---

# Game Features File

The optional file `features/featureful_server.cfg` in the game folder changes rules of the game without new code. It uses the format and the names of [Half-Life Featureful](https://github.com/FreeSlave/halflife-featureful). Without the file, the default values apply.

```
// comment
player_maxhealth 150
suit_sentences false
```

Every line has a name and a value. Text after `//` is ignored. Switches accept `true`/`false`, `yes`/`no`, `on`/`off` and `1`/`0`.

| Name | Default | Description |
| --- | --- | --- |
| `player_maxhealth` | 100 | Health of a player at the start, and the most a player can have. |
| `player_maxarmor` | 100 | The most armor a player can have. |
| `suit_sentences` | `true` | The suit speaks about injuries and its power. |
| `nosuit_allow_healthcharger` | `false` | Health chargers also work without the suit. |
| `doors_blocked_recheck` | `false` | A door goes on if the damage destroyed what was in the way. |
| `doors_blocked_fade_corpses` | `false` | A dead body that blocks a door disappears. |
| `handle_tiny_creatures` | 0 | Cockroaches and hornets under moving brushes: 0 nothing special, 1 they get crushed, 2 they are ignored. |
| `opfor_grunts_dislike_civilians` | `false` | Military allies (class 19) attack scientists and guards instead of helping them. |
| `racex_dislike_alien_military` | `true` | Race X and alien grunts and slaves fight each other. |
| `racex_dislike_gargs` | `true` | Race X and gargantuas (class 22) fight each other. |
| `racex_dislike_alien_monsters` | `false` | Race X and other aliens fight each other. |
| `blackops_classify` | `false` | Human and male assassins are of the class of the black ops, not of the military. |
| `medic_drop_healthkit` | `false` | A dead `monster_human_medic_ally` that still has medicine drops an `item_healthkit`. |
| `monsters_eat_for_health` | `true` | Gonomes and pit drones regain health when they eat. |
| `scientist_random_heads` | 4 | Number of heads (1 to 4) a scientist can get if the map sets none. |

Other names from the file of Half-Life Featureful are accepted, but they have no effect yet. They are listed in the console with `-dev 2`.

## Errors

If a value is wrong, the default stays in use. The host of the game sees a notice in the center of the screen, and the console shows the file, the line and the reason:

```
features/featureful_server.cfg:9: "player_maxarmor" must be a number from 0 to 9999, not "abc"
```

The console command `game_features` reads the file again and prints all values. A new health value applies the next time the player spawns.
