# calc_velocity_polar

Turns a velocity by the angles of this entity.

Numbers, vectors and names in the keys are described in [Values in map logic](../map_values.md).

## Properties

- **`Name`** - Entity name
- **`Angles`** - Angles by which the velocity is turned
- **`Velocity`** (`netname`)
- **`Factor`** (`factor`) - Number that multiplies the result
- **`Offset`** (`message`) - Vector that is added at the end

## Spawnflags

- **`Length 1`** - Sets the length to 1 before the factor is used

## Notes

The old name `noise` for the factor works as well.
