# locus_variable

Remembers a position, a velocity and a number at the time it is activated. Other entities can ask for them later.

Numbers, vectors and names in the keys are described in [Values in map logic](../map_values.md).

## Properties

- **`Name`** - Entity name
- **`Position`** (`m_iszPosition`)
- **`Velocity`** (`m_iszVelocity`)
- **`Number`** (`m_iszRatio`)
- **`Name of children`** (`m_iszTargetName`) - If this is set, each activation creates a new entity with this name that has the values
- **`Target`** (`m_iszFireOnSpawn`) - Activated afterwards, the activator is the entity with the values
- **`Life of children`** (`m_fDuration`) - Time in seconds, 0 for no limit
