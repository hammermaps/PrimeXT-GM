# env_dynlight

A dynamic light source. It can work as a spot light with an adjustable beam angle or as an omnidirectional light.

It can also project textures and video onto surfaces, which can be used, for example, to create a movie projector. See [func_screenmovie](./func_screenmovie.md) for supported video formats.

## Properties

- **`Name`** - Light source targetname
- **`Parent`** - Targetname of the object the light source will follow
- **`Color (R G B)`** - Light color (in R G B format)
- **`Distance`** - Light radius (in units)
- **`Brightness`** - Light brightness
- **`Cutoff Angle`** - Light beam angle (in degrees)
- **`Texture`** - Name of the projected texture
- **`Media file`** - Path to the projected video file, relative to the `media/` folder
- **`Appearance`** - Standard light style used while the light is on
- **`Custom Appearance`** - Custom light style pattern used while the light is on
- **`TurnOnStyle`** - Light style used while turning on
- **`TurnOnTime`** - Time in seconds the light stays in the turn-on state before switching to the on state
- **`TurnOffStyle`** - Light style used while turning off
- **`TurnOffTime`** - Time in seconds the light stays in the turn-off state before switching to the off state
- **`OnStyle`** - Light style used while on
- **`OffStyle`** - Light style used while off

:::tip Tip
To make the light source omnidirectional, set the `Cutoff Angle` parameter to `0`.
:::

:::danger Warning
To avoid artifacts, it is advisable not to set the `Cutoff Angle` parameter above 170 degrees.
:::

## Spawnflags

- **`Start Off`** - Light source initially appears switched off
- **`Enable Lensflare Effect`** - Enables the lensflare effect
- **`Disable Shadows`** - Disables shadows from this light source
- **`Disable Bump`** - Disables normal maps for this light source

## Performance

The effect of a light source on game performance depends heavily on its settings. For example, using shadows negatively affects performance. The configurations below are listed in descending order of their impact on FPS.

1. An omnidirectional light with shadows is approximately as computationally expensive as six spot lights with shadows
2. A spot light with shadows
3. A spot light without shadows / an omnidirectional light without shadows

:::danger Warning
Before using an omnidirectional light with shadows, make sure you really need it, as this type of light has a significant impact on scene performance and should be avoided where possible. In some cases, you can replace an omnidirectional light with a spot light with a wide beam angle (>120 degrees).
:::

## Notes

- When projecting a video file, playback loops. The entity has no settings to change this behavior (at least for now)
- The light source can be attached using the parent system
- The light color can be configured using *rendercolor*
