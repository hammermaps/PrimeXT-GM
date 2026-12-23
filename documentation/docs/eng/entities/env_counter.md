# env_counter
A counting decade that can be assigned special "key" states, shift digits to the next decade in a chain, and more.

:::tip Tip
- Activation with the **`+`** prefix increments the counter by 1; activation with the **`-`** prefix decrements it by 1.
- Activation with the **`<`** prefix and no value alternately shows or hides the counter digit. This can be used for a "current input digit" effect. It does not affect the counter's internal state; the effect is purely visual.
- Activation with a value sets the counter to that value. If the counter is linked in a chain, higher decades also receive the set command. This also makes the digit visible if it was hidden by a previous command (for a blinking effect).
- The counter can also be reset to zero with the **`<`** prefix by activating it with the **`-1`** parameter.
- Activation with the **`>`** prefix resets the counter to zero. This also affects the other counters in the chain.
- This entity can be used to create an elevator floor indicator, digital clock, combination lock, logic puzzle, arcade machine, and more.
:::

## Properties
- **`Name`** - Entity name
- **`Target`** - Name of the object to activate
- **`Parent`** - Name of the entity this object will be attached to
- **`Global Entity Name`** - Global entity name
- **`Reflection`** - Entity reflection type in mirrors
- **`Render FX`** - Visual effect type
- **`Render Mode`** - Texture display mode
- **`FX Amount`** - Opacity level (0 - transparent, 255 - opaque)
- **`FX Color`** - Color (depends on the selected Render Mode)
- **`Topcolor & Bottomcolor`** - Top and bottom colors from the palette
- **`Pitch Yaw Roll`** - Object orientation angles
- **`Decimal Model/Sprite`** - Path to the custom model or sprite
- **`Max Frame to Reset`** - Limits the upper count to the specified value
- **`Current Frame`** - Current frame
- **`Scale`** - Scale
- **`Frame to return ON`** - Frame number at which the entity switches to the ON state
- **`Condition to return ON`** - Condition for switching to the ON state
0 — equal to
1 — greater than or equal to
2 — less than or equal to
