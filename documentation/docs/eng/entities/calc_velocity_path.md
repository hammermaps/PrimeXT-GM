# calc_velocity_path

Gives the way from one position to another, for example for an object that shall fly to the player.

Numbers, vectors and names in the keys are described in [Values in map logic](../map_values.md).

## Properties

- **`Name`** - Entity name
- **`Start`** (`target`) - Position, the place of this entity if empty
- **`Destination`** (`netname`)
- **`The destination is a`** (`armorvalue`) - `0` Position, `1` Offset from the start
- **`Length`** (`health`) - `0` Distance, `1` 1, `2` 1 / distance, `3` 1 / (distance * distance), `4` Distance * distance
- **`Factor`** (`factor`) - Number that multiplies the result
- **`Ends at obstacles`** (`frags`) - `0` No, `1` Walls, `2` Walls and glass, `3` Walls and monsters, `4` Walls, glass and monsters

## Notes

The old name `noise` for the factor works as well.
