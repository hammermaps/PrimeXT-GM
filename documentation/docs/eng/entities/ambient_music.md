# ambient_music

An entity for playing background music or ambience in an area. The sound plays in the background, is unaffected by the player's position or orientation on the map, and has no position in space.

Supported audio file formats: `.mp3`, `.wav`, `.ogg`, `.opus`

## Properties

- **`Name`** - Entity name
- **`File name`** - Path to the sound file relative to the game directory (for example, `media/Half-Life1.mp3`)

## Spawnflags

- **`Start On`** - Playback starts when the entity spawns
- **`Loop`** - Loop playback
