# scripted_sentence

This entity makes a monster speak a sentence. Available sentences are listed in `sound\sentences.txt`.

## Properties

- **`Name`** - Entity name
- **`Target`** - Name of the entity to activate
- **`Delay before trigger`** - Time before activation is triggered
- **`KillTarget`** - Target to remove after the sentence
- **`Sentence Name`** - Sentence to play
- **`Speaker Type`** - Name of the monster that speaks the sentence
- **`Sentence Time`** - Sentence duration
- **`Search Radius`** - Radius for finding a monster to speak the sentence
- **`Delay Before Refire`** - Delay before the sentence starts
- **`Listener Type`** - Name of the entity the monster will look at
- **`Volume 0-10`** - Volume (0-10)
- **`Sound Radius`** - Sound radius

## Spawnflags

- **`Fire once`** - Activates only once
- **`Followers only`** - Activates only if the monster is following the player
- **`Interrupt speech`** - Allows this sentence to interrupt a sentence that is already being spoken (forces the speaker to talk, except when dead)
- **`Concurrent`** - Allows other characters to keep talking while this sentence plays
- **`Require the listener`** - Waits until the listener is within the radius
- **`Listener looks at the speaker`** - Turns the head
- **`Speaker turns to the listener`** - Turns the body
- **`Listener turns to the speaker`** - Turns the body
- **`Try once`** - Gives up if nobody can speak

## Notes

- Enter "player" in **`Listener Type`** to make the speaker look at the player while talking.
- Make sure **`Sentence Name`** starts with "`!`". For example, enter !BA_LETMEOUT for the sentence BA_LETMEOUT.
