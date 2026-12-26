---
sidebar_position: 24
---

# Visuals

Sprites, beams, lights and models of effects have names, for example `Spore.Blow`. The optional file `templates/visuals.json` in the game folder changes them without new code. Format and names are those of [Half-Life Featureful](https://github.com/FreeSlave/halflife-featureful). A template of an entity can change them for single entities, see [Entity Templates](entity_templates.md).

```json
{
    "Spore.Light": { "color": [255, 80, 20], "radius": 200 },
    "Spore.Blow": { "sprite": "sprites/mymod/blast.spr", "scale": [1.5, 2.5] }
}
```

Only the values in the file change, the others stay as they are.

| Key | Values |
| --- | --- |
| `model` or `sprite` | File of a model or sprite. |
| `rendermode` | `normal`, `color`, `texture`, `glow`, `solid`, `additive` |
| `color` | `[255, 128, 0]`, `"255 128 0"` or `"#FF8000"` |
| `alpha` | 0 to 255, can be a range |
| `renderfx` | `normal`, `constant glow`, `distort`, `hologram`, `glow shell` |
| `scale` | 0 to 100, can be a range |
| `framerate` | Frames per second, can be a range |
| `width`, `noise`, `scrollrate` | Of beams, 0 to 255 |
| `beamflags` | List of `sine`, `solid`, `shadein`, `shadeout` |
| `life` | Seconds, 0 to 25.5, can be a range |
| `radius`, `decay` | Of lights: size in units, can be a range, and how much it shrinks per second |
| `wave` | `cylinder`, `torus`, `disk` for rings |

A range is `[min, max]`, `"min,max"` or `{ "min": 1, "max": 2 }`; the game picks a random value for every effect.

The console command `dump_visuals [beginning of the name]` shows all visuals of the current map with their values. Wrong values are ignored and reported like those of [sound scripts](sound_scripts.md#finding-errors).

## Visuals of the game

| Name | Used by |
| --- | --- |
| `Spore.Model`, `.Sprite`, `.Trail`, `.Spray`, `.Blow`, `.BlowAlt`, `.Light` | `spore` |
| `Spore.AmmoSprite` | `ammo_spore` |
| `ShockBeam.Sprite`, `.Beam1`, `.Beam2`, `.Light`, `.Shell` | `shock_beam`; the shell surrounds a monster that was hit |
| `DisplacerBall.Sprite`, `.ArmBeam`, `.HitBeam`, `.Ring`, `.Light` | `displacer_ball` |
| `WallHealth.Tank` | `item_healthcharger` |
| `SuitRecharge.Glass`, `.Beam` | `item_recharge` |
| `NuclearBomb.Timer`, `.Button` | `item_nuclearbomb` |
| `Op4Mortar.Trail` | `mortar_shell` |
| `Gonome.Guts` | `gonomeguts` |
| `Pitdrone.Spike`, `.SpikeTrail` | `pitdronespike` |
| `Pitdrone.TinySpit` | `monster_pitdrone` |
| `ShockTrooper.MuzzleFlash` | `monster_shocktrooper` |
| `TorchGrunt.Beam`, `.DynLight` | `monster_human_torch_ally` |
| `Voltigore.ChargeBeam`, `.DeathBeam` | `monster_alien_voltigore` |
| `ChargedBolt.Sprite`, `.Beam`, `.HitBeam` | `charged_bolt` |
| `Archer.PowerupLight`, `.ZapLight` | `monster_archer` |
| `Kingpin.PlasmaBall`, `.Trail`, `.ShockInner`, `.ShockOuter`, `.EntLight` | `kingpin_plasma_ball` |
| `Kingpin.PlasmaCluster.Sprite`, `.Leftover`, `.Beam`, `.BeamAlt`, `.Particle`, `.ParticleAlt`, `.EntLight` | `env_plasmacluster` |
| `Kingpin.Glow`, `.Teleport`, `.TeleportTrailBeam`, `.Escape`, `.EscapeEnd`, `.EscapeWave`, `.DeathBeam`, `.DeathEndBeam`, `.EscapeBeam`, `.EscapeEndBeam`, `.PlasmaClusterBeam` | `monster_kingpin` |
| `Vortigaunt.` `ZapBeam`, `PowerupBeam`, `RevivalBeam`, `PowerupLight`; colours for all of them: `ZapBeamColor`, `ArmBeamColor`, `BeamLightColor` | `monster_alien_slave` |
| `Garg.` and `BabyGarg.` `Eye`, `FlameWide`, `FlameNarrow` | `monster_gargantua`, `monster_babygarg` |
| `Houndeye.` `Wave1` (alone), `Wave2`, `Wave3`, `Wave4` (squads of two, three, four) | `monster_houndeye` |
| `Controller.` `EnergyBall` (in the hands), `HeadOpenLight`, `HeadShootLight`, `EnergyBallLight`, `HeadBall`, `HeadBallBeam`, `HeadBallLight`, `ZapBall` | `monster_alien_controller` |
| `Bullsquid.` `Spit`, `ToxicSpit`, `Fleck`, `TinySpit` | `monster_bullchicken` |
| `Hornet.` `Trail`, `TrailAlt`, `Puff` | `hornet` |
| `Apache.` and `Osprey.` `FallingSmoke`, `DamageSmoke`, `Fireball`, `BlastCircle`; only the Apache: `CrashSmoke`, `RocketSmoke`, `RocketTrail` | `monster_apache`, `monster_osprey` |
| `RoboCop.Eye`, `.Beam`, `.BeamSpot`, `.ShockWave1`, `.ShockWave2`, `.ShockWave3` | `monster_robocop` |
| `Flybee.` `Ball`, `BallTrail`, `Zap`, `ZapBeam`, `ZapBeamAlt` | `monster_flybee` |
| `Archer.ZapBeam` | `monster_archer` |
| `Nihilanth.` `IrritationBall`, `IrritationLight`, `HandLight`, `DyingBeam` | `monster_nihilanth` |
| `NihilanthHVR.` `RechargerSphere`, `AbsorbingBeam`, `DissipationLight`, `Zap`, `ZapBeam`, `ZapLight`, `Teleport`, `TeleportLight`, `DyingBall` | energy balls of the Nihilanth |
| `BigMomma.` `Mortar`, `MortarSpray` | spit of `monster_bigmomma` |
| `Garg.Stomp`, `BabyGarg.Stomp` | stomp attacks, `env_stompshooter` uses `Garg.Stomp` |
| `Turret.Glow` | eye of `monster_turret` |
| `Tripmine.Beam` | `monster_tripmine` |
| `Mortar.Beam` | `monster_mortar` |
| `RPG.Trail`, `Grenade.Trail` | rockets and grenade rounds |
| `Wreckage.Smoke` | `cycler_wreckage` |
| `PowerShield.Render`, `PowerShield.Debris` | `power_shield` of an entity template |
| `PassiveRegen.Sprite`/`Particle`/`Beam`, `ActiveRegen.Sprite`/`Particle`/`Beam` | effects of regeneration from an entity template |
| `Tor.Slam`, `Tor.Beam`, `Tor.Beam2`, `Tor.SummonBeam`, `Tor.SummonSprite` | `monster_alien_tor` |
| `Flybee.ZapWave` | `monster_flybee` |
| `Floater.Blow`, `.BlowAlt`, `.BlowSpray`, `.BlowLight` | `monster_floater` |
| `PitWorm.Beam`, `.EyeGlow`, `.EyeLight` | `monster_pitworm` |
| `GeneWorm.EyeLight` | `monster_geneworm` |
| `GeneWorm.Cloud` | `env_genewormcloud` |
| `GeneWorm.SpawnGlow`, `.SpawnGlowLight`, `.SpawnTeleSprite`, `.SpawnTeleLight`, `.SpawnTeleBeam`, `.SpawnTeleBeamHit` | `env_genewormspawn` |
| `Wire.Lightning` | `env_electrified_wire` |
