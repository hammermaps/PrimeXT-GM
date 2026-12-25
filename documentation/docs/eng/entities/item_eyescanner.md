# item_eyescanner

A retinal scanner. When it is used or triggered, it opens, scans for three seconds and then fires one of two targets, depending on who used it.

## Properties

- **`Target if unlocked`** (`unlocked_target`), **`Target if denied`** (`locked_target`) - What is fired after the scan
- **`Delay before trigger`** (`delay`) - Seconds between the result and the target
- **`Name or class that may unlock`** (`unlockersname`) - For example `monster_scientist`, `player` or the name of a monster. If it is empty, everyone except players may unlock it
- **`Custom Granted Sound`** (`noise`), **`Custom Denied Sound`** (`noise1`), **`Custom Beep Sound`** (`noise2`) - Sound files for this scanner only
- **`Granted Sentence`** (`granted_sentence`), **`Denied Sentence`** (`denied_sentence`) - Sentence such as `!SC_OKA`, said after the result
- **`Delay before the sentence`** (`sentence_delay`) - `0` uses the skill value `eyescanner_sentence_delay`
- **`Alternative Model`** (`model`) - Normally `models/eye_scanner.mdl`, which is not part of PrimeXT
- **`Template`** (`ent_template`) - See [entity templates](../entity_templates.md)

## Spawnflags

- **`Solid`** (4) - Players can't walk through it

## Notes

- To let a scientist open a door, make a [scripted_sequence](scripted_sequence.md) with the animation `retina`, the scanner in `m_iszFireOnAnimStart` and `m_targetActivator` `2`, so that the scientist counts as the one who used it.
- While a scan is running, players can't use it again. A monster that may unlock it still can.
