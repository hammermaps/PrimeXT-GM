# calc_ratio

Takes a number, changes it and gives the result.

Numbers, vectors and names in the keys are described in [Values in map logic](../map_values.md).

## Properties

- **`Name`** - Entity name
- **`Number`** (`target`)
- **`Transformation`** (`impulse`) - Angles are in degrees. `0` None, `1` 1 - X, `2` -X, `3` 1 / X, `4` X * X, `5` 1 / (X * X), `6` Square root, `7` Cosine, `8` Sine, `9` Tangent, `10` Inverse cosine, `11` Inverse sine, `12` Inverse tangent
- **`Add`** (`netname`) - Number that is added after the transformation
- **`Factor`** (`message`) - Number that multiplies the sum
- **`Minimum`** (`min_value`) - No limit if empty
- **`Maximum`** (`max_value`) - No limit if empty
- **`Outside of the limits`** (`frags`) - Turning back and continuing need both limits. `0` Use the nearest limit, `1` Continue at the other limit, `2` Turn back at the limit
- **`Round the number`** (`base_cast_mode`) - `0` No change, `1` Round, `2` Round down, `3` Round up, `4` Cut off decimals
- **`Round the result`** (`result_cast_mode`) - `0` No change, `1` Round, `2` Round down, `3` Round up, `4` Cut off decimals

## Notes

The order is: round, transform, add, multiply, limit, round. Without a result, for example for 1 / 0, the entity that asks does nothing. The old names `noise` and `noise1` for the limits work as well.
