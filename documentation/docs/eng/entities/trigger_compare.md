# trigger_compare

Compares two numbers when it is activated.

Numbers, vectors and names in the keys are described in [Values in map logic](../map_values.md).

## Properties

- **`Name`** - Entity name
- **`First number`** (`initial_value`)
- **`Second number`** (`compare_value`)
- **`Test`** (`testtype`) - What the first number must be compared with the second: `0` Equal, `1` Greater or equal, `2` Greater, `3` Less or equal, `4` Less, `5` Not equal
- **`Target if passed`** (`pass_target`)
- **`Target if not passed`** (`fail_target`)
- **`Target if equal`** (`trigger_on_equal`)
- **`Target if not equal`** (`trigger_on_not_equal`)
- **`Target if less`** (`trigger_on_less`)
- **`Target if greater`** (`trigger_on_greater`)
- **`Target without a result`** (`trigger_on_fail`) - Activated if a number is missing, for example because the entity does not exist

## Notes

It can be used as a master: it is on while the test is passed. The other targets do not depend on the test.
