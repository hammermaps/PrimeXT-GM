---
sidebar_position: 26
---

# Keys of Monsters

All monsters have these keys in addition to the usual ones. [monstermaker](entities/monstermaker.md) passes them on, [trigger_configure_monster](entities/trigger_configure_monster.md) changes most of them later.

| Key | Meaning |
| --- | --- |
| `TriggerAltCondition` | Second condition for `TriggerTarget`. Whichever is met first fires it. |
| `trigger_on_death` | Fired when the monster dies, in addition to `TriggerTarget`. |
| `classify` | Class for the relationships, the same as `m_iClass`. See [NPC Classes](npc_classes.md). |
| `is_player_ally` | 1 turns the side: enemies become allies of the player and the other way round. |
| `prisonerto` | Class that doesn't attack this monster and isn't attacked by it. |
| `ignoredby` | Class that doesn't attack this monster. The monster itself still attacks. |
| `bloodcolor` | -1 no blood, 1 red, 2 yellow, otherwise a color of the palette. |
| `gibmodel` | Model of the gibs. |
| `gib_policy` | 1 prefers gibs, 2 avoids them. |
| `field_of_view` | Cosine of half the angle: 0.5 sees 120 degrees, -1 everything. 0 is the usual value. |
| `soundmask` | Sounds the monster hears: 1 combat, 2 world, 4 player, 8 carcass, 16 meat, 32 danger, 64 garbage. -1 hears nothing, 1024 plus others removes these from the usual ones. |
| `minhullsize`, `maxhullsize` | Corners of the box, for example `-16 -16 0` and `16 16 72`. |
| `followage_policy` | Allies: 1 follows only by script and ignores use, 2 declines instead. |

| Spawnflag | Meaning |
| --- | --- |
| 65536 | The corpse isn't solid. |
| 524288 | The player can't push the monster away. |
| 1048576 | The monster also acts without a player nearby. This costs time, use it only where it is needed. |

## Wandering

With `freeroam` a monster without a task walks from node to node of the map (`info_node`):

| Where | Values |
| --- | --- |
| `worldspawn` | 1: all monsters wander |
| monster, `monstermaker` | 0 as the map says, 1 never, 2 always |
| `trigger_configure_monster` | -1 back to the map, 0 no change, 1 never, 2 always |

Enemies, damage and dangerous sounds end a walk at once. A monster with a path (`target`) and one that follows the player do not wander. After a walk it rests until the player can see that part of the map.

It works for all monsters that walk or fly, those of Opposing Force included, and for soldiers that come down a rope. Flying monsters need air nodes (`info_node_air`). Turrets, `monster_barnacle`, `monster_tentacle`, `monster_bloater`, helicopters and other monsters without a walk of their own stay where they are.

## Behaviour of single monsters

**Vortigaunts** collect energy from what they zap: it heals them first and is then kept, up to their full health. With energy they walk to a badly hurt Vortigaunt and heal it. With the skill value `islave_revival` (on in hard) they also revive a dead one, once for each. The key `energy` gives a start value, a squad leader has a full store. `islave_zap_rate` is the speed of the zap. The coil attack, summoning and charging the suit of featureful are not there.

| Key | Monsters | Meaning |
| --- | --- | --- |
| `tolerance` | Barney, Otis, scientists, allied soldiers | How much fire from the player they take: 1 angry at once, 2 the usual, 3 and 4 more, 5 and 6 never |
| `bodystate` | `monster_barney`, `monster_otis` | Gun at start: -1 random, 0 holstered, 1 drawn |
| `standgroundrange` | `monster_human_grunt` | Shoots from its place until the enemy is this close |
| `laycrabs` | `info_bigmomma` | From this node on: 1 lay headcrabs, 2 don't, 3 toggle |

`info_bigmomma` with flag 4 makes Big Momma forget its enemies on arrival, `monster_bigmomma` with flag 1024 lays no headcrabs.
`func_tracktrain` with `touch_proxy_name` has a point of that name following it.
