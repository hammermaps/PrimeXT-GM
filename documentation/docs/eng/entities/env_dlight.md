# env_dlight

Simple dynamic light without shadows. [env_dynlight](env_dynlight.md) has more options. Both work on all maps, also on original maps in the format BSP30.

## Properties

- **`Position`** (`message`) - [map value](../map_values.md), the entity itself if it is empty. With `Position is the name of an entity` it is a name or `!activator`
- **`Color`** (`rendercolor`)
- **`Radius`** (`renderamt`) - In units
- **`Duration`** (`health`) - In seconds, `0` stays on until it is triggered again

## Spawnflags

- **`Only once`** - Removes the entity after the duration
- **`Start on`** - Without a name it is always on
- **`Position moves`** - Follows the position. With an entity that has a visible model the movement is exact, otherwise it is updated ten times a second
- **`Position is the name of an entity`**
