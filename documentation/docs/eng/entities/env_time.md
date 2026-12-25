# env_time

Keeps the time of day and sends it to clocks. The time continues in the next levels.

## Properties

- **`Start time`** - Hours, minutes and seconds, for example `12 30 0`. Only the first env_time of a game sets it
- **`Speed`** - 1 is real time, 60 lets an hour pass in a minute
- **`env_counter for hours and minutes`** - Receives the time in minutes, once per second
- **`env_counter for hours, minutes and seconds`** - Receives the time in seconds, once per second
