# env_shockwave

Growing ring like the attack of a houndeye. It is only an effect and doesn't hurt.

## Properties

- **`Position`** (`m_iszPosition`) - [map value](../map_values.md), the entity itself if it is empty
- **`Sprite`** (`netname`) - `sprites/shockwave.spr` if it is empty
- **`Color`**, **`Opacity`** - Look of the wave
- **`Duration`** (`m_iTime`) - In 0.1 seconds
- **`Growth of the radius in a second`** (`m_iRadius`) - In units. The final radius depends on the duration, too: 1000 with a duration of 0.2 seconds is 200
- **`Height of the wave`** (`m_iHeight`) - In units
- **`Scroll rate`**, **`Distortion`**, **`Framerate`**, **`First frame`** - Animation of the sprite
- **`Shape`** (`m_cType`) - Cylinder, torus or disk

## Spawnflags

- **`Centered`** - The position is the middle of the wave, not its lower edge
- **`Repeatable`** - Without it the entity is removed after the first use
