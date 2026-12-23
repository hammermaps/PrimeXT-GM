# player_keycatcher

This entity extends the logic functionality of **trigger_impulse**. It catches player buttons to trigger events on the map.

## Properties

- **`Name`** - Entity name
- **`Master`** - Master used to lock the entity. A locked player_keycatcher does not fire its targets
- **`Key To Catch`** - Name of the button to watch. Each **player_keycatcher** can watch one button (any button)
- **`Fire On Pressed`** - Target fired once when the player presses the watched button
- **`Fire On Hold`** - Target fired every frame while the player holds the watched button
- **`Fire On Release`** - Target fired once when the player releases the watched button

## Notes

- A map can contain up to 64 entities of this type.
- You can create several **player_keycatcher** entities that watch the same button. You can watch their state (button pressed — STATE_ON, button released — STATE_OFF).
- Virtual button mappings:
  - attack - Primary attack button
  - jump - Jump
  - duck - Crouch
  - forward - Move forward
  - back - Move backward
  - use - Activate
  - left - Turn left
  - right - Turn right
  - moveleft - Move left
  - moveright - Move right
  - attack2 - Secondary attack
  - run - Run
  - reload - Reload
  - alt1 - Free button; assign it with the console command **`bind <key> +alt1`**
  - score - Free button (Xash mod only); assign it with the console command **`bind <key> +score`**
- The position of **player_keycatcher** in the world does not matter.
- Avoid using this entity in multiplayer because it watches button presses from all players on the server.
- The entity does not work if the player is frozen with **trigger_playerfreeze** or the **Freeze Player** spawnflag on **trigger_camera**, because the engine clears held buttons and they cannot be caught.
