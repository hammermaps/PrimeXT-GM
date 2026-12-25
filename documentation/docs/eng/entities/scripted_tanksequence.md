# scripted_tanksequence

Takes control of a gun (`func_tank` and the other types): turns it, fires and gives it back. Triggering it again ends it early.

- **`Tank to affect`** (`m_iszEntity`)
- **`Turn to`** (`m_iTurn`)
  - *Don't turn* (0)
  - *Match sequence angle* (1) - A positive pitch points up
  - *Face sequence* (2)
  - *Face enemy* (3) - `Enemy to face`, a name or a class. If empty, the gun looks for an enemy itself. Nothing happens if there is no living enemy
- **`Fire gun`** (`m_iShoot`) - Never, once at the end, constantly, or as soon as the gun has faced the target
- **`Halt condition`** (`m_iUntil`) - None, the gun faces the target, or the enemy dies. Then `Trigger on halt` (`target`) is triggered
- **`Time limit`** (`m_fDuration`) - In seconds. Then `Trigger on timeout` (`netname`) is triggered
- **`Tank state afterwards`**, **`Control afterwards`**, **`Laser Spot afterwards`** - Changes the flags *Active*, *Controllable* and *Laser Spot* of the gun

Flags:

- **`Dump player`** (1) - Takes the gun from a player. Without it the sequence doesn't start while a player uses the gun
- **`Repeatable`** (2) - Otherwise the entity is removed after the sequence
