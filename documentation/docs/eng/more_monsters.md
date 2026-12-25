---
sidebar_position: 32
---

# More Monsters

These monsters come from halflife-featureful. Their models and sounds are not part of this project.

## Panthereye

`monster_panthereye` (also `monster_panther`) claws at close range and leaps at enemies up to 256 units away. It also leaps when it finds no way to them. Panthereyes of the same kind form squads.

## Floater

`monster_floater` flies towards its enemy. Within 128 units it swells, gets faster and bursts after 2.1 seconds. It also bursts when it dies or when its enemy stands on it. The explosion hurts with blast and acid.

- With the spawn flag "wait until provoked" it ignores the player until it is hurt or hears an explosion or a shot. Floaters of the same `netname` get angry together.
- Triggering it makes it swell at once.

## Civilian

`monster_civilian` behaves like a scientist, but cannot heal. Set `model` for another look. Its sounds are `Civilian.Pain` and `Civilian.Die`.
