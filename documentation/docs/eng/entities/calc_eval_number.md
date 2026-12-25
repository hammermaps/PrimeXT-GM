# calc_eval_number

Calculates with two or three numbers. Other entities can ask for the result. When it is activated, it also sends the result to another entity.

Numbers, vectors and names in the keys are described in [Values in map logic](../map_values.md).

## Properties

- **`Name`** - Entity name
- **`First number`** (`left_operand`)
- **`Second number`** (`right_operand`)
- **`Third number`** (`third_operand`) - Optional, the operation is used again
- **`Operation`** (`operation`) - `0` Add, `1` Subtract, `2` Multiply, `3` Divide, `4` Rest of a division, `5` Smaller number, `6` Greater number
- **`Minimum`** (`min_value`) - No limit if empty
- **`Maximum`** (`max_value`) - No limit if empty
- **`Outside of the limits`** (`clamp_policy`) - `0` Use the nearest limit, `1` Continue at the other limit, `2` Turn back at the limit
- **`Send the result to`** (`store_result`) - Entity that gets the result with the trigger type `Set`, for example a [game_number](game_number.md)
- **`Target`** (`target`) - Activated after the calculation
- **`Target without a result`** (`trigger_on_fail`) - Activated if there is no result, for example for a division by 0
- **`Use as a vector`** (`vector_mode`) - `0` No, `1` X 0 0, `2` 0 Y 0, `3` 0 0 Z
- **`Round the first number`** (`first_cast_mode`) - `0` No change, `1` Round, `2` Round down, `3` Round up, `4` Cut off decimals
- **`Round the second number`** (`second_cast_mode`) - `0` No change, `1` Round, `2` Round down, `3` Round up, `4` Cut off decimals
- **`Round the third number`** (`third_cast_mode`) - `0` No change, `1` Round, `2` Round down, `3` Round up, `4` Cut off decimals
- **`Round the result`** (`result_cast_mode`) - `0` No change, `1` Round, `2` Round down, `3` Round up, `4` Cut off decimals
