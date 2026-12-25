<!-- generated from primext.fgd by scripts/fgd_docs.py, do not edit: write a page by hand instead -->

# monster_human_grunt_ally

Human Grunt (Ally) (a point entity).

## Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `netname` | string | Squad Name |  |
| `head` | choices | Head: -2 = Random, -1 = Chosen by the weapon, 0 = Gas mask, 1 = Beret, 2 = Ops mask, 3 = Bandana white, 4 = Bandana black, 5 = Military police, 6 = Major, 7 = Beret black | -1 |
| `weapons` | choices | Weapons: 0 = None, 1 = 9mmAR, 3 = 9mmAR + HG, 5 = 9mmAR + GL, 8 = Shotgun, 10 = Shotgun + HG, 16 = M249, 18 = M249 + HG | 3 |
| `sequence` | Choices | Animation Sequence (editor): 0 = walk1, 1 = run, 2 = victorydance, 3 = cower, 4 = smflinch, 5 = launchgrenade, 6 = throwgrenade, 7 = idle1, 8 = idle2, 9 = combatidle, 10 = frontkick, 11 = crouching_idle, 12 = crouching_wait, 13 = crouching_mp5, 14 = standing_mp5, 15 = reload_mp5, 16 = crouching_shotgun, 17 = standing_shotgun, 18 = reload_shotgun, 19 = crouching_saw, 20 = standing_saw, 21 = reload_saw, 22 = advance_signal, 23 = flank_signal, 24 = retreat_signal, 25 = drop_grenade, 26 = limpingwalk, 27 = limpingrun, 28 = 180L, 29 = 180R, 30 = dieback1, 31 = dieforward, 32 = diesimple, 33 = diebackwards, 34 = dieheadshot, 35 = diegutshot, 36 = barnacled1, 37 = barnacled2, 38 = barnacled3, 39 = barnacled4, 40 = dead_on_stomach, 41 = deadstomach, 42 = deadside, 43 = deadsitting, 44 = dead_on_back, 45 = dead_headcrabed, 46 = hgrunt_dead_stomach, 47 = dead_canyon, 48 = repel_jump, 49 = repel_repel, 50 = repel_shoot, 51 = repel_land, 52 = repel_die, 53 = sitting, 54 = sitting2, 55 = sitting3, 56 = react, 57 = holding_on, 58 = open_floor_grate, 59 = hgrunt_on_stretcher, 60 = crawling, 61 = of2a2_speech_idle, 62 = of2a2_death_speech, 63 = of1a6_get_on, 64 = cpr, 65 = mic_idle1, 66 = mic_idle2, 67 = mic_idle3, 68 = mic_idle4, 69 = mic_stand, 70 = interogation, 71 = interogation_idle, 72 = shoot_shotgun | 7 |
| `tolerance` | choices | Tolerance to friendly fire: 0 = Default, 1 = Angry at once, 2 = Low, 3 = Average, 4 = High, 5 = Never angry, 6 = Never angry, no alerts | 0 |

## Spawnflags

| Flag | Meaning |
| --- | --- |
| 32 | SquadLeader |
| 1024 | Don't Drop Wpn |

## Common keys

It also has the keys of [Monster](common_keys.md#monster), [Target](common_keys.md#target), [Targetname](common_keys.md#targetname), [Reflection](common_keys.md#reflection), [RenderFields](common_keys.md#renderfields), [RenderFxChoices](common_keys.md#renderfxchoices), [Angles](common_keys.md#angles), [TalkMonster](common_keys.md#talkmonster).
