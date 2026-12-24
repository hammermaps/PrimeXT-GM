# light_spot

A static light source. Use an **info_null** or **info_target** entity to specify the light direction. You can also set the beam slope and direction manually (less conveniently) with the "Pitch" and "Angle" properties.

## Properties

- **`Name`** - Entity name
- **`Pitch Yaw Roll`** - Rotation angles
- **`Fire with light's state`** - Target activated when the light changes to the on or off state
- **`Brightness`** - Light color (RGB: red, green, blue) and brightness
- **`Appearance`** - Light behavior type
- **`Custom Appearance`** - Custom light behavior. Set flicker parameters with combinations of letters from a to z, where "a" is an extinguished light and "z" is a lit light. For example, abcdedcba makes the light turn on, then off, and repeat
- **`TurnOnStyle`** - Lightstyle number used while turning the light on over the specified time
- **`TurnOnTime`** - Duration in seconds the light stays in the turn-on state before switching to the on state (uses **`TurnOnStyle`**)
- **`TurnOffStyle`** - Lightstyle number used while turning the light off over the specified time
- **`TurnOffTime`** - Duration in seconds the light stays in the turn-off state before switching to the off state (uses **`TurnOffStyle`**)
- **`OnStyle`** - Lightstyle number used while the light is on
- **`OffStyle`** - Lightstyle number used while the light is off
- **`ZHLT Fade`** - Set the fade level
- **`ZHLT Falloff`** - Set the fade calculation formula
- **`Inner (bright) angle`** - Angle of the cone around the direction axis. The area inside this cone receives the brightest light
- **`Outer (fading) angle`** - Like the inner angle, but the light gradually fades toward the outer edge
- **`Pitch`** - Angle in degrees at which the light points toward the ground
- **`Is Sky`** - Creates a skylight effect so light does not come from the source itself. Off by default

## Spawnflags

- **`Initially dark`** - Initially off

## Switchable lights

A light with a **`Name`** can be switched during the game. All lights with the same name share one light style, and a surface can be lit by at most 4 styles. A BSP30 map can have 32 switchable names, a [PXWM map](../supported_formats.md#building-and-converting-pxwm-maps) 4063.
