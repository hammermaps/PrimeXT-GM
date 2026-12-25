# particle_shooter

Shoots sprites one after the other or all at once. They move, grow and fade on their own. For complex effects use [env_particle](env_particle.md).

## Properties

- **`Direction`** (`direction`) - [map value](../map_values.md)
- **`Shoot at`** (`target`) - Position as [map value](../map_values.md), used if there is no direction. Without both the angles of the entity are used
- **`Position`** (`position`) - [map value](../map_values.md), the entity itself if it is empty
- **`Count`** (`num_particles`) - `-1` has no end
- **`Delay`** (`fire_delay`) - Seconds between two sprites, `-1` shoots all at once
- **`Life`** (`particle_life`), **`Speed`** (`particle_speed`)
- **`Variance of the direction`** (`vel_variance`) - In degrees
- **`Gravity`** (`gravity`) - `1` is normal, below `0` they rise
- **`Size`** (`particle_size`) - Half of a side in units
- **`Fade speed`** (`fade_speed`) - `0` fades over the whole life, otherwise loss of visibility at 30 steps in a second
- **`Growth`** (`scale_speed`) - Units at 30 steps in a second, below `0` they shrink
- **`Framerate`**, **`Render mode`**, **`FX amount`**, **`FX color`** - Look of the sprite

## Spawnflags

- **`Repeatable`** - Without it the entity is removed after the last sprite
- **`Spiral`** - They sway around their path
- **`Collide with the world`** - They bounce
- **`Animate`** - Plays the frames of the sprite
- **`Start on`**
- **`Vanish when it hits something`**
