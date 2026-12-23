# env_fade

An entity for the well-known video editing effect that gradually fills the screen with a specified color (fade-in), or, depending on the settings, reveals the image from darkness (fade-out).

## Properties

- **`Name`** - Entity name
- **`Duration`** - Transition time to the darkened state, in seconds
- **`Hold Fade`** - How long the screen remains dark, in seconds
- **`Fade Alpha`** - Opacity of the darkening (0 - fully transparent, 255 - fully opaque)
- **`Fade Color`** - Color of the darkening

## Spawnflags

- **`Fade From`** - Gradually transitions from the darkened state to normal
- **`Modulate`** - Uses the color specified in "Fade color"
- **`Activator Only`** - Fades only the player who activated this object
- **`Permanent`** - Keeps the fade regardless of "Hold Fade"

:::info Note
If `Duration` is set to 0, env_fade does nothing. For an abrupt overlay, set Duration to a very small value, such as 0.1.
:::
