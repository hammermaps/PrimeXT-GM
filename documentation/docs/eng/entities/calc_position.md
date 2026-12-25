# calc_position

Gives a position at an entity, for example its eyes.

Numbers, vectors and names in the keys are described in [Values in map logic](../map_values.md).

## Properties

- **`Name`** - Entity name
- **`Entity`** (`netname`) - Name of the entity, the activator if empty
- **`Position`** (`impulse`) - `Calculated position` uses the result of another `calc_*` entity. `0` Origin, `1` Eyes, `2` Top, `3` Center, `4` Bottom, `5` Attachment 0, `6` Attachment 1, `7` Attachment 2, `8` Attachment 3, `9` Random place inside, `10` Calculated position, `11` Body (target of monsters)
- **`Offset`** (`message`) - Vector that is added
