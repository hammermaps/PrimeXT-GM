# multi_watcher

Entity for implementing an if-else logic condition. It fires when specified entities are in the required states.

## Properties

- **`Name`** - Entity name
- **`Target('SmartEdit' for multiple)`** - Target activated when all conditions are met
- **`Delay`** - Time before firing
- **`Logic`** - Logic mode (AND, OR, NAND, NOR, XOR, XNOR). Enter the word in parentheses directly in the **logic** field.
- **`State To Watch`** - Shared state to watch for all entities. Leave blank to specify each entity's state individually. Valid states: ON, OFF, TURN ON, TURN OFF, IN USE, DEAD. Enter these words directly in the **state** field or beside each target name
- **`Target On Deactivation`** - Target activated when **multi_watcher** changes from ON (valid) to OFF (invalid).

## Spawnflags

- **`Start Off`** - Starts disabled; activate the entity to start watching (further activations toggle it on and off)

## Notes

- This entity can implement nearly any logic condition based on the internal state of entities. States are closely related to each entity's purpose: some entities, such as logic entities like **trigger_relay** and **trigger_auto**, are always off. Others can be IN USE while a player is using them. Elevators are ON while moving, and so on.

- Logic modes in plain language:
  - AND — All watched entities must enter the state specified in **multi_watcher** settings.
  - OR — One or more watched entities must enter the specified state.
  - NAND — Inverse of AND. Swaps **target** and **offtarget**.
  - NOR — Inverse of OR. Swaps **target** and **offtarget**.
  - XOR — Exclusive OR. Exactly one watched entity must enter the required state while the others remain in a known "false" state.
  - XNOR — Inverse of XOR.
- This entity is versatile and can be used for anything from combination locks to complex interactive scripted scenes that account for player actions.
- The entity is useful as a …
