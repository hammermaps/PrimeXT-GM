# trigger_changevalue

Changes a key of other entities while the game runs. It can do anything, also things that an entity does not expect, so test the result.

Numbers, vectors and names in the keys are described in [Values in map logic](../map_values.md).

## Properties

- **`Name`** - Entity name
- **`Entities`** (`target`)
- **`Key`** (`m_iszValueName`)
- **`Value`** (`m_iszNewValue`)
- **`The value is a`** (`value_type`) - Numbers, positions and velocities can come from other entities. `0` Text, `1` Number, `2` Position, `3` Velocity
- **`Operation`** (`m_iszValueType`) - `0` Replace, `1` Add, `3` Subtract, `2` Multiply, `4` Divide, `12` Rest of a division, `16` Power, `30` Smaller number, `31` Greater number, `5` Bits: and, `6` Bits: or, `13` Bits: either or, `15` Bits: clear, `11` Append text
- **`Target`** (`message`) - Activated afterwards, for example another trigger_changevalue

## Spawnflags

- **`Without X`** - Does not change X of a vector
- **`Without Y`** - Does not change Y of a vector
- **`Without Z`** - Does not change Z of a vector

## Notes

All keys can be replaced. The other operations need the old value, which is only known for the general keys that all entities have, for example `health`, `renderamt`, `origin`, `spawnflags` or `target`. If a vector is combined with a single number, the number is used for X, Y and Z. A `health` of 0 does not kill a monster, use a `trigger_hurt` for that.
