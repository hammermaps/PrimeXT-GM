# game_text

An entity that displays a message on the screen.

## Properties

- **`Name`** - Entity name
- **`Target`** - Name of the entity activated after **game_text** is triggered
- **`Message text`** - Text displayed on the screen
- **`X`** - Text position on the screen along the X axis (left to right), from 0.0 to 1.0; -1 centers the text on the axis
- **`Y`** - Text position on the screen along the Y axis (top to bottom), from 0.0 to 1.0; -1 centers the text on the axis
- **`Text effect`** - Text appearance effect ("0" - Fade In/Out, "1" - Credits, "2" - Scan Out)
- **`Color1`** - Main text color
- **`Color2`** - Highlight color
- **`Fade in time (or character scan time)`** - Time in seconds for the text to appear
- **`Fade out time`** - Time in seconds for the text to disappear
- **`Hold time`** - Time in seconds the text remains on screen
- **`Scan time (scan effect only)`** - Delay between drawing letters and lines when using the Scan Out effect
- **`Text channel`** - Text can be displayed on one of four channels. When different game_text entities use the same channel, the previous message is erased
- **`Master`** - Name of the master that enables this entity

## Spawnflags

- **`All players`** - If checked, the text is displayed for all players
