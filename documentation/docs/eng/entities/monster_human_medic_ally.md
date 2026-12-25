<!-- generated from primext.fgd by scripts/fgd_docs.py, do not edit: write a page by hand instead -->

# monster_human_medic_ally

Human Medic (Ally) (a point entity).

## Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `netname` | string | Squad Name |  |
| `head` | choices | Head: -1 = Random, 0 = White, 1 = Black | -1 |
| `weapons` | choices | Weapons: 1 = Desert Eagle, 9 = Desert Eagle + HG, 2 = 9mm handgun, 10 = 9mm handgun + HG, 4 = Needle only | 1 |
| `sequence` | Choices | Animation Sequence (editor): 0 = walk1, 1 = run, 2 = victorydance, 3 = cower, 4 = smflinch, 5 = throwgrenade, 6 = idle1, 7 = idle2, 8 = combatidle, 9 = frontkick, 10 = crouching_idle, 11 = crouching_wait, 12 = crouching_mp5, 13 = standing_mp5, 14 = reload_mp5, 15 = advance_signal, 16 = flank_signal, 17 = retreat_signal, 18 = drop_grenade, 19 = limpingwalk, 20 = limpingrun, 21 = 180L, 22 = 180R, 23 = pull_needle, 24 = store_needle, 25 = give_shot, 26 = dieback1, 27 = dieforward, 28 = diesimple, 29 = diebackwards, 30 = dieheadshot, 31 = diegutshot, 32 = barnacled1, 33 = barnacled2, 34 = barnacled3, 35 = barnacled4, 36 = dead_on_stomach, 37 = deadstomach, 38 = deadside, 39 = deadsitting, 40 = repel_jump, 41 = repel_repel, 42 = repel_shoot, 43 = repel_land, 44 = repel_die, 45 = open_floor_grate, 46 = heal_crouch | 6 |
| `tolerance` | choices | Tolerance to friendly fire: 0 = Default, 1 = Angry at once, 2 = Low, 3 = Average, 4 = High, 5 = Never angry, 6 = Never angry, no alerts | 0 |

## Spawnflags

| Flag | Meaning |
| --- | --- |
| 32 | SquadLeader |
| 1024 | Don't Drop Wpn |

## Common keys

It also has the keys of [Monster](common_keys.md#monster), [Target](common_keys.md#target), [Targetname](common_keys.md#targetname), [Reflection](common_keys.md#reflection), [RenderFields](common_keys.md#renderfields), [RenderFxChoices](common_keys.md#renderfxchoices), [Angles](common_keys.md#angles), [TalkMonster](common_keys.md#talkmonster).
