# ambient_generic

A point sound source with many settings.

Supported audio file formats: `.mp3`, `.wav`, `.ogg`, `.opus`

## Properties

- **`Name`** - Entity name
- **`Parent`** - Name of the entity this entity will be attached to
- **`Sound File Path`** - Path to the sound file relative to the game directory (for example, `media/title1.opus`)
- **`Entity to play from`** - The sound comes from this entity instead (also `!activator`), for example from a monster
- **`Channel of that entity`** - A new sound on the same channel of the entity replaces the old one. Voices of monsters use `Voice`
- **`Volume`** - Sound volume. Values (0 - 10), where 10 is the loudest
- **`Dynamic Presets`** - Various sound presets
- **`Start Volume`** - Initial sound volume
- **`Fade in time`** - Time in seconds for the sound volume to increase from its initial value (Start Volume) to its final value (Volume)
- **`Fade out time`** - Time in seconds for the sound volume to decrease from its final value (Volume) to its initial value (Start Volume)
- **`Pitch`** - Sets the sound pitch. Scaled from 100 (default); lower values mean a lower pitch, and higher values mean a higher pitch
- **`Start Pitch`** - Sets the pitch at which the sound starts when spinning up and stops when spinning down
- **`Spin up time`** - Sets how long the sound takes to spin up from Start Pitch to Pitch. Ranges from 0 (instant) to 100 (very long)
- **`Spin down time`** - Sets how long the sound takes to spin down from Pitch to Start Pitch. Ranges from 0 (instant) to 100 (very long)
- **`LFO type`** - LFO waveform: 0 off, 1 square, 2 triangle, 3 random
- **`LFO rate`** - Sets the rate of pitch change with LFO effects. Ranges from 0 (no change) to 1000 (very fast change)
- **`LFO mod pitch`** - Sets how much the pitch changes with LFO effects. Ranges from 0 (no change) to 100 (very large changes)
- **`LFO mod vol`** - Sets how much the volume changes with LFO effects. Seems to correspond to lower pitches. Ranges from 0 (no change) to 100 (silence)
- **`Incremental spinup count`** - Sets how many times ambient_generic can be started for its pitch to increase above the pitch at which it was already playing. Setting a nonzero value disables sound toggling and prevents the sound from turning off, even after it has been started that many times

## Spawnflags

- **`Play Everywhere`** - If checked, the sound can be heard throughout the map, from any location
- **`Small Radius`** - If checked, the sound can be heard at a short distance (up to 800 units)
- **`Medium Radius`** - If checked, the sound can be heard at a medium distance (up to 1250 units)
- **`Large Radius`** - If checked, the sound can be heard at a long distance (up to 2000 units)
- **`Start Silent`** - If checked, the sound will be off and will not play when the map starts; it must be turned on with a button or trigger
- **`Not Toggled`** - If checked, the sound file will play once (without looping). Activate it again to play the sound again

## ambient_extraspeaker

The same keys as `ambient_generic`. The sound plays from an own, invisible entity that follows the target, or the player when no target is set. It does not take over the sound channels of what it follows, so radio and narrator messages can go along with the player.
