# trigger_lightstyle

A trigger for controlling light styles used by static lighting.

## Properties

- **`Name`** - Entity name
- **`Target to affect`** - Name of the light
- **`New Appearance`** - New light appearance set after the **`Hold time`** expires, if specified, or immediately if no hold time is specified
- **`Custom Appearance`** - Custom flicker style applied to the target entity
- **`Fade time`** - Creates a smooth fade in the light
- **`Hold time`** - Time before the light style specified in **`New Appearance`** is set

:::info Note
Static lighting has limitations. It applies to a light style rather than an individual light, and one style can be shared by several light sources. Avoid changing light style **0**, as this changes the lighting across the whole map. You can give [light_environment](./light_environment) a unique style to create a basic day and night cycle.
:::
