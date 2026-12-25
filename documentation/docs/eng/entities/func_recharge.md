# func_recharge

A brush on a wall that gives armor while a player holds the use key. The empty charger shows the second texture of an animated pair (`+0` and `+A`). [item_recharge](item_recharge.md) is the same as an animated model.

## Properties

- **`Trigger On First Use`** (`TriggerOnFirstUse`) - Fired once, when a player takes the first charge
- **`Trigger On Empty`** (`TriggerOnEmpty`) - Fired when nothing is left
- **`Trigger On Recharged`** (`TriggerOnRecharged`) - Fired when it is full again
- **`Amount`** (`CustomJuice`, also `capacity`) - How much it gives in all. `0` uses the skill value
- **`Custom Start Sound`**, **`Custom Loop Sound`**, **`Custom Denied Sound`**, **`Custom Recharge Sound`** (`CustomStartSound` and so on) - Sound files for this charger only. For all of them, use [sound scripts](../sound_scripts.md)

## Spawnflags

- **`Starts empty`** (1) - Nothing is in it until another entity turns it on
- **`Direct use only`** (16) - The player has to look at the charger

## Notes

- Another entity can switch it: `on` fills it, `off` empties it, `toggle` does the opposite of the current state.
- The skill value `suitcharger_rate` is the amount in 0.1 seconds, normally 1.
- The player needs the suit. It fills up to the most armor of the player, which `game_player_settings` can change.
- It fills up by itself only in multiplayer.
