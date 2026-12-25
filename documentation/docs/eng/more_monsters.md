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

## Robo Grunt

`monster_robogrunt` fights like a human grunt, with the sentences `RB_*` of `sentences.txt`. Its armour takes four fifths of the damage of bullets, claws and clubs; energy beams, explosions, mortars, shocks, frost, acid and crushing hurt fully. It does not bleed, throws sparks when badly damaged and blows up after its death. `monster_robogrunt_repel` comes down on a rope.

## Heavy Weapons Grunt

`monster_hwgrunt` carries a minigun. He spins it up and keeps firing, 100 rounds at most, and goes on for a moment when the enemy hides. There is no weapon for the player to pick up. `monster_hwgrunt_repel` comes down on a rope.

## Baby Gargantua

`monster_babygarg` is the young of the gargantua. It claws, kicks, breathes short flames and sends a small stomp wave. It has no armour: every weapon hurts it, and it dies like other animals instead of exploding.

## Black Ops Osprey

`monster_blkop_osprey` is the transport of the Black Ops. It works like `monster_osprey`, looks different and lets male assassins down on ropes. It brings back as many as there are on the map when it starts.

## Stukabat

`monster_stukabat` flies, spits poison from a distance and claws at close range. Without an enemy it looks for a ceiling to hang from, where it sees all around but only 256 units far; a sound wakes it. After a victory it lands and eats. It falls to the ground when it dies. The model `models/stukabat.mdl` is part of Half-Life. Set `model` for another look.

## Archer

`monster_archer` (also `monster_archerfish`) is a fish of Xen for water. It bites enemies in the water and throws lightning at those within 260 units. It does not hurt its own kind with it.

## Flybee

`monster_flybee` circles its enemy in the air and steers around walls. It shoots four balls of energy, throws lightning that bursts half a second later where it hits, rams and kicks. Flybees are not hurt by these bursts.

## Tor

`monster_alien_tor` is a warrior with a staff. It stabs and swings, slams the ground when the player is close and shoots bursts of beams that lift the victim. It calls up to three alien grunts at a time. Its armor takes most of the damage of bullets and blows.

## Kingpin

`monster_kingpin` is a leader of Xen. It swipes, throws balls of plasma that follow their victim and sets clusters of lightning near it. A shield takes all damage until it is used up and fills up again from a reserve of the same size.

| Key | Meaning |
| --- | --- |
| `teleport_target` | Name of the entities it may teleport to. It goes to the free one closest to its enemy when it cannot reach it or hears a grenade. |
| `second_chance` | 1: flees once when badly hurt and gets a full shield. |

With spawnflag 32768 it leaves through a portal instead of dying. A `monstermaker` passes the keys on when they are written as `#teleport_target`. `env_plasmacluster` sets a cluster by itself.

## RoboCop

`monster_robocop` is a walking machine about three times as tall as the player. Up close it slams its fist and shakes everything around it. Farther away it follows its enemy with a laser and lets the marked place explode. Only explosions, energy and crushing hurt it, bullets glance off. When it breaks down it sheds its plates and burns.
