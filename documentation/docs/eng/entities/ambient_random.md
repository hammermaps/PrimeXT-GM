# ambient_random

Works like [ambient_generic](ambient_generic.md), but has up to five sounds. Each time it is switched on, it takes another one. The same sound never plays twice in a row, as long as the files are different.

## Properties

All properties of [ambient_generic](ambient_generic.md), and:

- **`Sound 2`** to **`Sound 5`** (`noise`, `noise1`, `noise2`, `noise3`) - More sound files, or sentences with `!` in front of the name

## Notes

A looping sound keeps playing until the entity is switched off, the next time another one plays. For single sounds set `Not Toggled` and `Start Silent`.
