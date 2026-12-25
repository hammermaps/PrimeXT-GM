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
