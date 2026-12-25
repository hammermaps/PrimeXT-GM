<!-- generated from primext.fgd by scripts/fgd_docs.py, do not edit: write a page by hand instead -->

# monster_human_torch_ally

Human Engineer (Ally) (a point entity).

## Keys

| Key | Type | Meaning | Default |
| --- | --- | --- | --- |
| `netname` | string | Squad Name |  |
| `weapons` | choices | Weapons: 1 = Desert Eagle, 5 = Desert Eagle + HG, 2 = Blow torch | 1 |
| `sequence` | Choices | Animation Sequence (editor): 0 = walk1, 1 = run, 2 = victorydance, 3 = cower, 4 = smflinch, 5 = throwgrenade, 6 = idle1, 7 = idle2, 8 = idle3, 9 = combatidle, 10 = frontkick, 11 = crouching_idle, 12 = crouching_wait, 13 = crouching_mp5, 14 = standing_mp5, 15 = reload_mp5, 16 = advance_signal, 17 = flank_signal, 18 = retreat_signal, 19 = drop_grenade, 20 = limpingwalk, 21 = limpingrun, 22 = 180L, 23 = 180R, 24 = dieback1, 25 = dieforward, 26 = diesimple, 27 = diebackwards, 28 = dieheadshot, 29 = diegutshot, 30 = barnacled1, 31 = barnacled2, 32 = barnacled3, 33 = barnacled4, 34 = dead_on_stomach, 35 = deadstomach, 36 = deadside, 37 = deadsitting, 38 = repel_jump, 39 = repel_repel, 40 = repel_shoot, 41 = repel_land, 42 = repel_die, 43 = open_floor_grate, 44 = cut_floor_grate, 45 = wounded, 46 = get_up, 47 = pull_torch_wgun, 48 = store_torch, 49 = pull_torch_nogun, 50 = cut_door_wgun, 51 = cut_door_nogun | 6 |
| `tolerance` | choices | Tolerance to friendly fire: 0 = Default, 1 = Angry at once, 2 = Low, 3 = Average, 4 = High, 5 = Never angry, 6 = Never angry, no alerts | 0 |

## Spawnflags

| Flag | Meaning |
| --- | --- |
| 32 | SquadLeader |
| 1024 | Don't Drop Wpn |

## Common keys

It also has the keys of [Monster](common_keys.md#monster), [Target](common_keys.md#target), [Targetname](common_keys.md#targetname), [Reflection](common_keys.md#reflection), [RenderFields](common_keys.md#renderfields), [RenderFxChoices](common_keys.md#renderfxchoices), [Angles](common_keys.md#angles), [TalkMonster](common_keys.md#talkmonster).
