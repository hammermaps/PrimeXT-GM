---
sidebar_position: 21
---

# Values in map logic

Some entities need a number, a position or a direction. You can write the value into the key or name an entity that is asked for it each time. This way a map can calculate with the health of a monster, the place of a player or the number of a counter.

## How a value is written

| Kind | Fixed value | Random value | Entity |
| --- | --- | --- | --- |
| Number | `10` | `1..5` | `my_counter`, also in a range: `1..my_counter` |
| Position, velocity | `100 0 64` | `0 0 0 .. 8 8 32` | `my_target` |

`*locus` and `!activator` mean the entity that started the action, for example the player who pressed a button. Names of entities must not begin with a digit here.

## What entities answer

| Entity | Number | Position | Velocity |
| --- | --- | --- | --- |
| Players, monsters, `func_breakable`, `func_pushable` | Health from 0 to 1 | Place | Movement |
| `func_healthcharger`, `func_recharge` | Rest from 0 to 1 | Center | Movement |
| `item_healthcharger`, `item_recharge` | Rest from 0 to 1 | Place | 0 |
| `game_counter`, `trigger_counter`, [game_number](entities/game_number.md) | The number | Place | 0 |
| [locus_variable](entities/locus_variable.md) | Remembered number | Remembered place | Remembered velocity |
| `calc_*` | See the entity | See the entity | See the entity |
| Everything else | 0 | Place, center for brushes | Movement |

## Entities

- [calc_position](entities/calc_position.md), [calc_velocity_path](entities/calc_velocity_path.md), [calc_velocity_polar](entities/calc_velocity_polar.md), [calc_subvelocity](entities/calc_subvelocity.md) and [calc_vecfromnums](entities/calc_vecfromnums.md) give positions and vectors.
- [calc_ratio](entities/calc_ratio.md), [calc_numfromvec](entities/calc_numfromvec.md) and [calc_eval_number](entities/calc_eval_number.md) give numbers.
- [locus_variable](entities/locus_variable.md) and [game_number](entities/game_number.md) hold values.
- [locus_beam](entities/locus_beam.md) and [env_soundmark](entities/env_soundmark.md) use positions.

## Finding mistakes

The console command `entity_calc <name>` shows all three values of an entity, with the host as the activator. If a name does not exist or entities ask each other in a circle, the console names the entity, and the entity that needs the value does nothing.
