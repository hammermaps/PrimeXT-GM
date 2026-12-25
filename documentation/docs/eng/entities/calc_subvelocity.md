# calc_subvelocity

Gives the velocity or the view direction of an entity.

Numbers, vectors and names in the keys are described in [Values in map logic](../map_values.md).

## Properties

- **`Name`** - Entity name
- **`Entity`** (`netname`) - Name of the entity, the activator if empty
- **`Value`** (`impulse`) - Directions have the length 1. `Calculated velocity` uses the result of another `calc_*` entity. `0` Velocity, `1` Direction, `2` View direction of a player, `5` Direction of attachment 0, `6` Direction of attachment 1, `7` Direction of attachment 2, `8` Direction of attachment 3, `10` Calculated velocity
- **`Factor`** (`factor`) - Number that multiplies the result
- **`Offset`** (`message`) - Vector that is added at the end

## Spawnflags

- **`Length 1`** - Sets the length to 1 before the factor is used
- **`Flip Z`** - Changes up and down
- **`Without X`** - Sets X to 0
- **`Without Y`** - Sets Y to 0
- **`Without Z`** - Sets Z to 0

## Notes

In `Factor` and `Offset` the name `*locus` means the chosen entity, not the activator. The old name `noise` for the factor works as well.
