# Fixes for halflife-featureful

Bugs of [halflife-featureful](https://github.com/FreeSlave/halflife-featureful) that were found while its features were ported to
PrimeXT-GM. Only bugs that were reproduced with its unmodified code and are gone with the patch are listed here.

All patches change only the server library. None of them needs a change of the engine: they were tested with an unmodified Xash3D FWGS.

Base: branch `featureful`, commit `e58793ee`. Apply with `git am 0*.patch` in this order.
Each patch can also be used alone, only 0008 needs 0007.

| Patch | Before | After | Map |
| --- | --- | --- | --- |
| 0001 | `scripted_sequence` with an unknown `m_fMoveTo` (3): the server crashes, signal 11 | Script waits without moving, the console names the value | `script3` |
| 0002 | `ambient_random`: 6 of 6 captions belong to the previous sound | 6 of 6 belong to the played sound | `rnd_cap` |
| 0003 | Osprey, order of grunt types: `a < b` and `b < a` are both true, a type with and one without a template count as equal | Valid order, both types are kept | - |
| 0004 | Osprey at the end of its path: the server hangs | Stays at the last corner | `osp_end` |
| 0004 | Closed path with only slow corners (speed below 400): the server hangs | Follows the path | `osp_slow` |
| 0004 | "Don't deploy" at the end of the path: flies to the origin of the map | Stays at the last corner | `osp_ndend` |
| 0004 | Unknown first target: jumps to the origin of the map | Stays in place, one message | `osp_nostart` |
| 0004 | Two corners with the speed 0: division by zero, invalid position | Flies to them | `osp_stops` |
| 0005 | `0 0 0 .. 1 2 100` is a random vector up to `1 1 2` | Up to `1 2 100` | `q_rvec` |
| 0006 | `calc_ratio` with the same minimum and maximum and "Wrap" or "Bounce": the server hangs | Result is the limit; other numbers give the same result as before | `q_wrap`, `q_bounce`, `q_wrapok` |
| 0007 | Two `calc_ratio`, `calc_position` or `calc_state` that refer to each other: the server crashes, signal 11 | No result, the console names the entity | `q_ratcyc`, `q_poscyc`, `q_stcyc`, `q_rngcyc`, `q_stok` |
| 0008 | `calc_position` with "Calc Position": the offset is ignored | The offset is added | `q_posoff` |
| 0009 | `calc_velocity_path` between two equal positions with a unit length: `-nan -nan -nan` | `0 0 0` | `q_path0` |
| 0010 | Random number with more than 127 characters before `..`: the server crashes, signal 6 | Works | `q_long` |
| 0011 | `trigger_check_state` with `*locus` as the entity: always on, because it checks itself | State of the activator | `q_locus` |
| 0012 | `trigger_changevalue` refuses "Replace" for keys outside of `entvars_t`, for example `max_delay`; the FGD says it works for all | The key is replaced | `q_replace` |
| 0013 | `trigger_motion`, "Rotate by [LV]" for the angles: an error, or turned by the velocity key instead | Turns by the angles key: `0 1 0` gives 90 degrees | `q_mrot` |
| 0014 | `scripted_tanksequence`: the time limit is never read, no end and no "Trigger on timeout" | Ends after the time limit and triggers the target | `t_time` |
| 0015 | `scripted_tanksequence` with "Don't turn": the tank turns to the angles `0 0 0` | Keeps its direction | `t_turn` |
| 0016 | `scripted_tanksequence` without an enemy: the next trigger, when there is one, only stops the sequence | The next trigger starts it | `t_enemy` |

## How it was tested

- Linux x64, GCC, `-D64BIT=ON`, server library on the dedicated server of Xash3D FWGS `5c0b95ca` with two slots, 45 seconds for each map (14 seconds for `q_*` and `t_*`).
- Temporary console output for the position of the osprey, the captions and the played sounds; it is not part of the patches.
- 0005 to 0016: no additional output. `trigger_changevalue` writes the results to the console with `-dev 2`, `trigger_motion` with its flag "Debug".
- 0003: standalone program with the structure taken from the source file.
- An osprey on a normal closed path flies exactly as before.
- Not tested: Windows, the engine of Half-Life, saved games, single player.

The maps are sources for `halflife.wad`. The sounds, models and `path_corner` settings are those of the game.
