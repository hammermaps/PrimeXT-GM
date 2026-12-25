# scripted_schedule, scripted_following

## scripted_schedule

Tells a monster what to do next without an animation: go away, hide, look at something. The monster does it when it is idle or alert. In combat, in a script or when it notices an enemy or a danger, it ignores the suggestion.

- **`Affected monster`** (`entity`) - All monsters with this name
- **`Schedule`**
  - *Clear* (0) - Ends a suggested schedule
  - *Move away from the spot* (1)
  - *Retreat from the spot* (2) - Looks for a place that can't be seen from the spot, otherwise goes away
  - *Investigate the spot and return* (3) - Goes there, waits 10 seconds and returns
  - *Turn to the spot* (4)
  - *Move to the spot* (5)
- **`Spot`** (`spot_entity`) - Entity, also `!activator`. If empty, the spot of the first two schedules is the place of the monster, for the others it is the `scripted_schedule`
- **`Min distance`**, **`Max distance`** - How far the monster goes away. When it goes to a spot, it stops at the minimum distance
- **`Movement`** - Walk, run or as usual for the schedule
- **`Spot is`** - *The entity* follows an entity that moves until the monster starts, *The position* doesn't

`info_node` entities are used if the map has them. Otherwise the monster only goes straight away or sideways.

## scripted_following

Lets a scientist or a security guard follow the player or stop following, without a sentence.

- **`Affected monster`** (`entity`)
- **`Action`** (`use_type`) - Start (1), stop (-1) or as it is activated (0): on, off or toggle
- **`Fire when it begins to follow`**, **`Fire when it stops`** - Only if that changed. The activator is the player
- **`Remove on fire`** (1)

If a script holds the monster, it begins to follow after the script. It doesn't follow if it is provoked, locked by its master or has the flag *Pre-Disaster*. The player is the activator, otherwise the first player.
