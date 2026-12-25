# env_sprite

This entity places sprites in a game location.

## Properties

- **`Name`** - Entity name
- **`Parent`** - Name of the entity to attach to
- **`Reflection`** - How the entity is reflected in mirrors
- **`Render FX`** - Visual effect type
- **`Render Mode`** - Texture display mode
- **`FX Amount`** - Opacity (0 - transparent, 255 - opaque)
- **`FX Color`** - Color (depends on the selected Render Mode)
- **`Topcolor & Bottomcolor`** - Top and bottom palette colors
- **`Pitch Yaw Roll`** - Angles
- **`Framerate`** - Sprite frame animation speed
- **`Sprite name`** - Path to a custom sprite
- **`Scale`** - Sprite scale

## Spawnflags

- **`Start On`** - If the env_sprite has a name, it must be activated by a button or another trigger to appear. Set this flag to show the sprite automatically from the start
- **`Play Once`** - If the sprite is animated, plays its animation only once. Activate env_sprite again to replay it
- **`Play once and remove`** - Removes the sprite after one run
