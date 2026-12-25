# trigger_motion

Sets or changes the place, the angles and the movement of an entity. Empty keys change nothing.

Numbers, vectors and names in the keys are described in [Values in map logic](../map_values.md).

## Properties

- **`Name`** - Entity name
- **`Entity`** (`target`) - `*locus` for the activator
- **`Position`** (`m_iszPosition`)
- **`The position`** (`m_iPosMode`) - `0` Replaces the place, `1` Is added to the place
- **`Angles`** (`m_iszAngles`)
- **`The angles are a`** (`m_iAngMode`) - `0` Direction to look at, `1` Direction to turn by, `2` Turn by pitch, yaw and roll
- **`Velocity`** (`m_iszVelocity`)
- **`The velocity`** (`m_iVelMode`) - `0` Replaces the velocity, `1` Is added, `2` Is a direction to turn the velocity by, `3` Is pitch, yaw and roll to turn the velocity by
- **`Turning speed`** (`m_iszAVelocity`) - Pitch, yaw and roll in degrees per second
- **`The turning speed`** (`m_iAVelMode`) - `0` Replaces the turning speed, `1` Is added
