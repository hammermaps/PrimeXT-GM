# item_nuclearbomb

A nuclear bomb in a case, as in Opposing Force. A button on it switches it on and off. While it is on, the timer blinks and ticks. It does not explode by itself.

## Properties

- **`Target`** (`target`) - Fired every time it is switched
- **`Delay before trigger`** (`delay`), **`KillTarget`** (`killtarget`) - As for other entities
- **`Initial State`** (`initialstate`) - `1` starts ticking
- **`Delay before next use`** (`wait`) - Seconds. `-1` allows only one use
- **`Alternative Model`** (`model`) - Normally `models/nuke_case.mdl`, which is not part of PrimeXT
- **`Template`** (`ent_template`) - See [entity templates](../entity_templates.md)

## Notes

- Other entities can switch it with `on`, `off` and `toggle`.
- The timer and the button are the [visuals](../visuals.md) `NuclearBomb.Timer` and `NuclearBomb.Button`.
