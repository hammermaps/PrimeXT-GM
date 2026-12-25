# env_rope

A rope hanging down from the entity. The player grabs it by touching it, climbs with forward and
back while looking up or down, swings with the same keys while looking ahead and jumps off.

## Properties

| Key | Meaning | Default |
| --- | --- | --- |
| `segments` | number of rope segments, 2 to 63 | 16 |
| `disable` | 1: the player cannot grab it | 0 |
| `bodymodel` | model of the segments; a model with more than 4 bones is bent as one rope | `models/rope16.mdl` |
| `endingmodel` | model of the last segment | `models/rope16.mdl` |

## Spawnflags

| Flag | Meaning |
| --- | --- |
| 2 | the rope is not taken into the next map |

The sounds are `Rope.Grab` and `Rope.Creak`, see [sound scripts](../sound_scripts.md).

## PhysX

With `physics` 1 the rope is a chain of PhysX capsules with spherical joints instead of the own simulation. It collides with
the world, brushes and rigid bodies (crates, gibs), pushes them and is pushed by them. Players hang on it as usual, their
weight pulls it straight. It passes players and monsters. What is too long for the room lies on the floor. Without PhysX the
key has no effect.
