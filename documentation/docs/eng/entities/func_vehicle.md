# func_vehicle

A brush the player can drive, with the keys of halflife-featureful. PhysX simulates the vehicle
as a rigid body on four sprung wheels; the brush follows that body, carries whoever stands on it
and pushes away what is in its way. Fast hits hurt.

## Building one

* Make the vehicle with an origin brush. Its nose points to -X.
* `target` names a `path_track`: the vehicle starts there, looking along the path. After that it
  drives freely, the path is not followed.
* A `func_vehiclecontrols` brush with `target` = name of the vehicle marks the driver's place.
  Stand on the vehicle inside that area and press use.

## Driving

Forward and back accelerate and brake, strafe or turn keys steer. Use or jump leaves the wheel.
An empty vehicle brakes by itself.

## Keys

| Key | Meaning |
| --- | --- |
| `speed`, `reverse_speed` | top speed forwards and backwards |
| `acceleration`, `deceleration` | how fast it gains and loses speed |
| `length`, `width` | size of the simulated body, at most the brush |
| `sounds`, `volume`, `brake_sound`, `ignition_sound` | engine sounds; Half-Life has no files for them, a mod has to bring them |
| `touch_proxy_name` | a `func_vehicle_proxy` of that name moves with the vehicle |

`trigger_vehiclecontrols` switches the controls of the targeted vehicle or train on and off.
Triggering the vehicle itself lets it roll or stops it.

## Differences to halflife-featureful

The vehicle tilts and jumps as the physics decide, `bank` is ignored. Without PhysX it stays
where the path puts it.
