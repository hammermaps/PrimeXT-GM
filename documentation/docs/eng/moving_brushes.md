---
sidebar_position: 22
---

# Doors, buttons and lifts

These keys are available for all moving brushes of a kind. The names are those of [Half-Life Featureful](https://github.com/FreeSlave/halflife-featureful).

## Targets for each step of a movement

For `func_door`, `func_door_rotating`, `func_water`, `momentary_door`, `func_plat`, `func_platrot` and `func_platform`. `func_train` has the first two.

| Key | Activated when |
| --- | --- |
| `fireonstart` | It starts to move |
| `fireonstop` | It stops |
| `fireonopening`, `fireonclosing` | It starts to open or to close |
| `fireonopened`, `fireonclosed` | It is open or closed |

Each key has a second one with `_triggerstate` at the end for the trigger type: `0` Off, `1` On, `2` Toggle. Without it the target gets Off. For a door with `Starts Open`, opening and closing are swapped, so the names always fit to what the player sees. For lifts the top is open.

## Things in the way

For the same entities, `func_train` and `func_tracktrain`.

- **`ignore_corpses`** - `1` moves through dead bodies without touching them
- **`instant_gib_corpses`** - `1` destroys bodies that are squeezed
- **`handle_tiny_creatures`** - Cockroaches and hornets: `-1` block it, `0` as set in the [game features file](game_features.md), `1` get crushed, `2` are ignored
- **`blocker_recheck`** (doors) - What happens after the blocker died from the damage: `1` the door goes on, `2` it turns around, `0` as set in the game features file

Dead bodies never stop a moving brush.

## Sounds

- **`soundradius`** - From `-2` (near) over `0` (normal) to `3` (everywhere)
- **`noise1`**, **`noise2`**, **`noise3`** (doors) - Files for the movement, the stop and the stop of the way back. They have priority over `movesnd`, `stopsnd` and `returnstopsnd`
- **`noise`** (buttons) - File instead of `sounds`
- **`locked_sound_override`**, **`unlocked_sound_override`** - Files instead of the numbers
- **`locked_sentence_override`**, **`unlocked_sentence_override`** - Groups of `sentences.txt` instead of the numbers

## Doors

- **`return_speed`** - Speed of the way back
- **`m_iObeyTriggerMode`** - Meaning of the trigger types On and Off: `0` none, `1` On opens and Off closes, `2` also turns around a moving door
- **`m_fIgnoreTargetname`** - `1` opens by touch although the door has a name. The spawnflag `1024` does the same
- **`directuse`** - With `Use Only`: `1` the player must look at it, `2` it does not work through walls

## Buttons

- **`usetype`** - Trigger type of the target: `-1` Off, `0` Toggle, `1` On. Toggle buttons also know `2` (On, then Off) and `3` (Off, then On)
- **`trigger_before_move`**, **`trigger_on_return`** - More targets, before the button moves and after it came back
- **`target_on_locked`** - Target if the master forbids the use, at most every 2 seconds
- **`wait_toggle`** - Pause in seconds until a toggle button can be used again
- **`directuse`** - As for doors
- Spawnflag `1024` asks the master again when a toggle button returns, spawnflag `16384` keeps players from using the button
