# trigger_skill_test

Activates targets that depend on the difficulty of the game.

## Properties

- **`Name`** - Entity name
- **`Test`** (`testtype`) - `0` Equal, `1` Greater or equal, `2` Greater, `3` Less or equal, `4` Less, `5` Not equal
- **`Difficulty`** (`comparand`) - `1` Easy, `2` Medium, `3` Hard
- **`Target if passed`** (`target`)
- **`Target if not passed`** (`target_on_fail`)
- **`Target on easy`** (`trigger_on_easy`)
- **`Target on medium`** (`trigger_on_medium`)
- **`Target on hard`** (`trigger_on_hard`)

## Notes

It can be used as a master, and it gives the difficulty as a number from 1 to 3 to other entities.
