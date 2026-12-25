# locus_beam

Creates a beam each time it is activated.

Numbers, vectors and names in the keys are described in [Values in map logic](../map_values.md).

## Properties

- **`Name`** - Entity name
- **`Start`** (`m_iszStart`) - This place if empty
- **`End`** (`m_iszEnd`) - This place if empty
- **`Start and end are`** (`impulse`) - A beam at an entity follows it. `0` Entity and entity, `1` Position and entity, `2` Position and position, `3` Position and direction
- **`Sprite`** (`m_iszSprite`)
- **`Brightness`** (`renderamt`) - 1 to 255
- **`Color`** (`rendercolor`)
- **`Width`** (`m_iWidth`)
- **`Distortion`** (`m_iDistortion`)
- **`First frame`** (`m_fFrame`)
- **`Scroll rate`** (`m_iScrollRate`)
- **`Duration`** (`m_fDuration`) - Time in seconds, 0 for no limit
- **`Damage`** (`m_fDamage`) - Damage for the first object in the way, a negative number heals
- **`Damage type`** (`m_iDamageType`) - `0` General, `1` Crush, `2` Bullet, `4` Slash, `8` Burn, `16` Freeze, `256` Shock, `512` Sonic, `1024` Energy beam, `16384` Drown, `65536` Nerve gas, `131072` Poison, `262144` Radiation, `1048576` Acid
- **`Name of the beams`** (`m_iszTargetName`)
- **`Target`** (`target`) - Activated afterwards, the activator is the beam
- **`Start attachment`** (`m_iStartAttachment`) - 1 to 4, 0 for the origin of the entity
- **`End attachment`** (`m_iEndAttachment`) - 1 to 4, 0 for the origin of the entity

## Spawnflags

- **`Ring`** - Draws a ring between two entities
- **`Start sparks`** - Sparks at the start
- **`End sparks`** - Sparks at the end
- **`Decal at the end`** - Leaves a mark at the end
- **`Fade start`** - Fades out at the start
- **`Fade end`** - Fades out at the end
- **`Solid`** - Draws the beam without transparency
- **`Sine`** - Draws a sine wave
