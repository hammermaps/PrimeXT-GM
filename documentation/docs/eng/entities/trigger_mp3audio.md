# trigger_mp3audio

Plays a music file for the player who activates it.

## Properties

- **`Name`** - Entity name
- **`Music file`** - Path in the game folder, for example `media/music.mp3`. Without a file the entity stops the music of any other entity.

## Spawnflags

- **`Remove on fire`** - Removes the entity after it has started the music. The music continues.
- **`Loop`** - Repeats the music

## Notes

Activating it again stops the music. The trigger types `On` and `Off` start and stop it directly. Music continues after loading a saved game. If no player is the activator, the only player of a single-player game hears the music. Use [ambient_music](ambient_music.md) for music with an intro, fading, or for all players.
