# trigger_impulse

This entity fulfills a long-standing mapper wish: legally activating an object in a level by pressing a control key.

## Properties

- **`Name`** - Entity name
- **`Target`** - Target on the map
- **`Master`** - Name of the blocking entity
- **`Impulse Filter`** - Impulse filter

## Notes

- Technically, activation works as follows: the user binds a desired key to an impulse from 1 to 50, for example:  
    `bind b "impulse 1"`  
    When the user presses `B`, the impulse is sent to the server. The player's code calls a universal target named `game_firetarget` with a value containing the impulse number. The `trigger_impulse` entity continues this chain and is configured in advance to use the `game_firetarget` target name.
- The specified impulse number can restrict activation to one impulse. If left empty, any invoked impulse activates it.
- The **Master** field lets the mapper block keys pressed by the player.
