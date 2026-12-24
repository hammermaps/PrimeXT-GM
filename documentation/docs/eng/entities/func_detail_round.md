# func_detail_round
Turns boxes into columns, pipes, arches, gates or balls. The compiler replaces every box brush of the entity by a round solid of the same size and adds it to the world as a detail brush. In the game the entity doesn't exist. See [Round shapes](../round_shapes.md) for examples, textures and limits.

The same keys work on all other brush entities, such as `func_door` or `func_rotating`.

## Properties
- **`Round shape`** (`_round`) - `cylinder`, `pipe`, `arch`, `gate`, `ball` or `dome`
- **`Round: direction`** (`_round_axis`) - Axis of the shape: `x`, `y` or `z`. By default columns and pipes stand upright, and the way through an arch or gate follows the thinner side of the box
- **`Round: segments`** (`_round_segments`) - Number of segments of a full circle. `0` chooses it from the size
- **`Round: wall thickness`** (`_round_wall`) - Thickness of pipes and arches, and of the thinnest part around the opening of a gate
- **`Round: size of the top`** (`_round_taper`) - Only for columns. `1` is straight, `0.5` has a top of half the size, `0` is a cone
