# env_streak

Burst of glowing tracers.

## Properties

- **`Count`** (`count`) - Tracers for each use
- **`Speed`** (`speed`) - In the direction
- **`Length`** (`scale`)
- **`Random speed`** (`randomness`) - Added in all directions
- **`Color`** (`tracer_color`) - One of twelve colors
- **`Shortest life`**, **`Longest life`** (`minlife`, `maxlife`) - In seconds, steps of 0.1
- **`Movement`** (`pt_type`) - How the tracers fall or spread
- **`Position`** (`message`), **`Direction`** (`netname`) - Each a [map value](../map_values.md). Without a direction only the random speed is used

## Spawnflags

- **`Only once`** - Removes the entity after the first use
- **`Angles are the direction`** - If there is no direction
