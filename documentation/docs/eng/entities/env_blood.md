# env_blood

An entity that sprays blood in different directions. The direction is determined by the "Angle" parameter.

## Properties

- **`Name`** - Entity name
- **`Parent`** - Name of the entity this object will be attached to
- **`Pitch Yaw Roll`** - Rotation angle
- **`Blood color`** - Blood color
- **`Amount of blood`** - Amount of blood ejected

## Spawnflags

- **`Random direction`** - Blood sprays in a random direction regardless of the set angle
- **`Blood stream`** - Blood is emitted as a stream
- **`On player`** - Blood comes from the player who activated env_blood
- **`Spray decals`** - When env_blood is activated, blood sprays from the entity or player and blood decals are also placed on the ground in the direction specified by "Angle" (bug)
