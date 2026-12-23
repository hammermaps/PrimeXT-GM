# func_screenmovie

This entity plays video on a brush texture. Supported video formats are `.avi`, `.mp4`, and `.webm`. Video length is unrestricted, but should still be kept within reasonable limits, as should video resolution. WebM is recommended because its compression is noticeably more efficient than MP4 with the H264 codec.

## Properties

- **`Name`** - Entity name
- **`Parent`** - Name of another entity this object will be attached to
- **`Reflection`** - Entity reflection type in mirrors (0 - allow reflections, 1 - do not reflect in mirrors, 2 - display only in mirrors)
- **`ZHLT Lightflags`** - Lighting flags for the map compiler
- **`Light Origin Target`** - Light direction source
- **`Invisible`** - Enable/disable brush visibility
- **`Non Solid`** - Enable/disable brush collision
- **`Path to Video`** - Video filename including its extension, relative to the `media/` folder

## Spawnflags

- **`Start On`** - Playback starts when the entity appears on the map
- **`Passable`** - Disable collision
- **`Looped`** - Loop video playback
- **`Monochrome`** - The video image will be monochrome (black and white)
- **`Allow Sound`** - Allow audio playback from the video

## Notes

- The brush face displaying the video must be covered with the `MOVIE` texture
- Activation with the `<` prefix and no parameter pauses playback. Activate again to resume.
- Activation with the `<` prefix and a parameter immediately seeks to the specified time in the video. The parameter is the number of frames to skip from the start of the video.
- Activation with the `>` prefix resets the current playback position to the start of the video.
- Regular activation with the `+` and `-` prefixes completely hides the screen and stops playback, or turns it back on.
