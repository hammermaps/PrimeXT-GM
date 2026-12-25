# trigger_audio

Plays a music file for the player who activates it.

## Properties

- **`Name`** - Entity name
- **`Music file`** - Path in the game folder, for example `media/music.ogg`. Supported formats are `.mp3`, `.ogg` (Vorbis), `.opus`, `.flac` and `.wav`. Without an extension the game looks for all of them, without a folder it looks into `media`. Without a file the entity stops the music of any other entity.

## Spawnflags

- **`Remove on fire`** - Removes the entity after it has started the music. The music continues.
- **`Loop`** - Repeats the music

## Notes

Activating it again stops the music. The trigger types `On` and `Off` start and stop it directly. Music continues after loading a saved game. If no player is the activator, the only player of a single-player game hears the music. Use [ambient_music](ambient_music.md) for music with an intro, fading, or for all players.

Maps for halflife-featureful can keep the name `trigger_mp3audio`, it is the same entity.
