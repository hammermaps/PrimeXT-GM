# env_postfx_controller

Activates various post-processing effects for players in the area. You can tune a preset by eye with the `r_postfx_showmenu` console command, then use the resulting values to configure this entity.

## Properties

- **`Name`** - Entity name
- **`Fade-in (seconds)`** - Time over which the effects are smoothly applied, in seconds
- **`Brightness`** - Brightness multiplier, from -1.0 to 1.0
- **`Saturation`** - Color saturation multiplier, from zero to infinity
- **`Contrast`** - Color contrast multiplier, from zero to infinity
- **`Red Level`** - Red level multiplier, from 0.0 to 1.0
- **`Green Level`** - Green level multiplier, from 0.0 to 1.0
- **`Blue Level`** - Blue level multiplier, from 0.0 to 1.0
- **`Vignette Scale`** - Vignette effect visibility, from 0.0 to 1.0
- **`Film Grain Scale`** - White noise / film grain effect amount, from 0.0 to 1.0
- **`Color Accent Scale`** - Color accent effect amount, from 0.0 to 1.0
- **`Accent Color (R G B)`** - Color used for the accent effect, as three space-separated values from 0.0 to 1.0. Areas that do not match this color lose their color and become black and white.

## Spawnflags

- **`Fade Out`** - Smoothly resets the post-processing effects to their default values over the specified time
- **`Activator Only`** - Applies the VFX preset only to the player who activated this entity
