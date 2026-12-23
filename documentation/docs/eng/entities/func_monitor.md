# func_monitor
A real-time monitor rendered onto a brush texture, displaying an image from a camera. It can be black and white.

## Properties
- **`Name`** - Entity name
- **`Reflection`** - Entity reflection type in mirrors (0 - allow reflections, 1 - do not reflect in mirrors, 2 - display only in mirrors)
- **`Light Origin Target`** - Light direction source
- **`Invisible`** - Enable/disable monitor visibility
- **`Non Solid`** - Enable/disable monitor collision
- **`Parent`** - Name of the entity this entity will be attached to
- **`ZHLT Lightflags`** - Lighting flags for the map compiler
- **`Camera`** - Name of the camera providing the image
- **`Field of View`** - Field of view. Changing this value will distort the projection.

## Spawnflags
- **`Start On`** - On by default when the map starts
- **`Passable`** - Disable collision for the monitor
- **`Usable`** - Pressing +use switches to fullscreen mode
- **`Square Image`** - Use the horizontal FOV value for both dimensions (produces a square camera image)
- **`Black/White`** - The image on the screen will be black and white

## Notes
- The brush texture displaying the image must be named `Monitor`
- Monitors can see themselves through the camera, but this should not be overused because it negatively affects performance.
- Note that a black-and-white monitor will still show a color image in fullscreen mode.
- The tracking camera can be changed during gameplay with the **trigger_changetarget** entity
- An enabled monitor glows in the dark; a disabled one does not.
- If the monitor image is upside down, simply rotate the texture in the map editor.
