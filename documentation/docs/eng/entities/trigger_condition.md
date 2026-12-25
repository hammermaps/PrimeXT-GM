# trigger_condition

Compares a key of an entity with a value and activates a target for each result. It checks again and again while it is on, or once for each activation.

## Properties

- **`Name`** - Entity name
- **`Entity`** (`target`) - Name of the entity, `*locus` for the activator
- **`Key`** (`m_iszValueName`) - For example `health`, `frags` or `m_iClass`
- **`Value`** (`m_iszCheckValue`)
- **`Second entity`** (`m_iszSourceName`) - Takes the value from a key of this entity instead
- **`Key of the second entity`** (`m_iszSourceKey`)
- **`Test`** (`m_iCheckType`) - What the key must be compared with the value. `0` Equal, `1` Not equal, `2` Less, `3` Greater, `4` Less or equal, `5` Greater or equal, `6` Has one of the bits
- **`Target if true`** (`netname`)
- **`Target if false`** (`message`)
- **`Activate`** (`m_iCheckBehaviour`) - `0` When the result changes, `1` Also while it stays true, `2` Also while it stays false, `3` After each check
- **`Interval`** (`m_fCheckInterval`) - Seconds between two checks, 0 for every frame

## Spawnflags

- **`Start off`** - Waits for the first activation
- **`Without X`** - Ignores X of vectors
- **`Without Y`** - Ignores Y of vectors
- **`Without Z`** - Ignores Z of vectors
- **`Check once`** - Checks once for each activation instead of switching on and off
- **`Keep activator`** - The targets get the original activator, otherwise this entity
- **`Ignore first result`** - Waits for the first change
- **`Check at once`** - Does not wait for the interval after it is switched on

## Notes

Texts can only be equal or not. Positions and other vectors can be compared with a vector for equality, all other tests use the length, or the single number if two axes are ignored. The entity can be used as a master: it is on while the test is true.
