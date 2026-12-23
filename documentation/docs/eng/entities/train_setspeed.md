# train_setspeed

An entity for dynamically changing the speed and direction of a **func_tracktrain**.

## Properties

- **`Name`**  - Entity name
- **`Target`** - Name of the object to activate
- **`Delay before trigger`**  - Time in seconds before the object is activated
- **`KillTarget`** - Name of the object to destroy after activation
- **`Train Name`**  - Name of the train to which the new speed will be applied
- **`Time To New Speed`**  - Time in seconds for the train to reach the specified speed
- **`New Speed`**  - New speed
- **`Speed Up Type`**  - Speed application mode:
 0 — immediate
 1 — over the specified time

## Spawnflags

- **`Act. train on start`** - Activate **func_tracktrain** at startup
- **`Debug Mssgs`** - Print debug information about train startup, stopping, and current speed to the console

:::info Note
The entity is mainly intended to smoothly slow a train as it approaches a station and smoothly accelerate it when departing. Doing the same with specially placed **path_track** entities and the required speed values is inconvenient. The entity can also provide more complete train control, since it can activate the train, stop it, and change its direction.
:::
