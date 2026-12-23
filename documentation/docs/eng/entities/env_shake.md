# env_shake

This entity creates an earthquake effect. When activated, it shakes the players' cameras.

## Properties

- **`Name`** - Entity name
- **`Parent`** - Name of the entity to attach to
- **`Amplitude 0-16`** - Determines the magnitude of the earthquake
- **`Effect radius`** - Earthquake effect radius, in units
- **`Duration`** - Duration of the earthquake, in seconds
- **`0.1 = jerk, 255.0 = rumble`** - Frequency; higher values make the earthquake stronger

## Spawnflags

- **`GlobalShake`** - The earthquake affects the entire map

:::info Note
If the player is not standing on the ground when this entity is activated, the screen shake will have no effect.
:::
