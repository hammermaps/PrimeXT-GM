# calc_state

Combines the states of two entities. It can be used as a master and as an entity of another `calc_state`.

## Properties

- **`Name`** - Entity name
- **`First entity`** (`left_operand`)
- **`Second entity`** (`right_operand`)
- **`Operation`** (`operation`) - `0` And, `1` Or, `2` Not and, `3` Not or, `4` Different, `5` Equal
- **`If the first one is missing`** (`left_fallback`) - `0` Error, `1` Is off, `2` Is on
- **`If the second one is missing`** (`right_fallback`) - `0` Error, `1` Is off, `2` Is on
- **`Target`** (`target`) - Activated with `On` or `Off`
- **`Target if off`** (`fire_when_false`)
- **`Target if on`** (`fire_when_true`)

## Spawnflags

- **`Debug mode`** - Writes each result to the console

## Notes

The targets are only used when it is activated.
