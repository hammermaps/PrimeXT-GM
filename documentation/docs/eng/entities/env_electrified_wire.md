# env_electrified_wire

A [rope](env_rope.md) under current: it hurts who touches it, throws sparks and lightning.
Triggering it switches the current off and on again. It starts switched on.

## Properties

All keys of `env_rope`, and:

| Key | Meaning | Default |
| --- | --- | --- |
| `sparkfrequency` | sparks and jolts at the tip: one chance in this many, 10 times a second; 0 = none | 3 |
| `bodysparkfrequency` | the same for every other segment | 100 |
| `lightningfrequency` | the same for lightning between two segments | 150 |
| `xforce`, `yforce`, `zforce` | strength of the jolts | 0 |
| `dmg` | damage of a touch | 1 |

## Spawnflags

| Flag | Meaning |
| --- | --- |
| 2 | the wire is not taken into the next map |
| 4 | triggering obeys the trigger type (on, off) instead of always toggling |

The look of the lightning is the visual `Wire.Lightning`, see [visuals](../visuals.md).

`physics` 1 works as for [`env_rope`](env_rope.md).
