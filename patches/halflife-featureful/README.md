# Fixes for halflife-featureful

Bugs of [halflife-featureful](https://github.com/FreeSlave/halflife-featureful) that were found while its features were ported to
PrimeXT-GM. Only bugs that were reproduced with its unmodified code and are gone with the patch are listed here.

Base: branch `featureful`, commit `e58793ee`. Apply with `git am 000*.patch`; the patches change different places and can be used alone.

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

## How it was tested

- Linux x64, GCC, `-D64BIT=ON`, server library on the dedicated server of Xash3D FWGS `5c0b95ca` with two slots, 45 seconds for each map.
- Temporary console output for the position of the osprey, the captions and the played sounds; it is not part of the patches.
- 0003: standalone program with the structure taken from the source file.
- An osprey on a normal closed path flies exactly as before.
- Not tested: Windows, the engine of Half-Life, saved games, single player.

The maps are sources for `halflife.wad`. The sounds, models and `path_corner` settings are those of the game.
