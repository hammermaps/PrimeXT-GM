---
sidebar_position: 20
---

# Subtitles

The game shows the text of spoken sentences at the bottom of the screen. Only sentences and sounds that have an entry in `sound/captions.txt` get a subtitle, and only players who are close enough to hear them see it. The files use the format of halflife-featureful.

## Colors

`sound/captions_profiles.txt` gives every speaker a color. The name has two lowercase letters, followed by red, green and blue:

```
sc 225 225 225
ba 0 115 255
```

## Texts

Each line of `sound/captions.txt` has the name of the sentence from `sound/sentences.txt`, the speaker and the text:

```
// comment
BA_LATE ba Morning, Mr. Freeman.
SC_LONG !12 sc This text stays for 12 seconds.
SC_ANSWER ^3 sc This text appears after 3 seconds.
```

- `!` and a number set the time in seconds. Without it, the time depends on the length of the text.
- `^` and a number delay the text.
- For the sound of an [ambient_generic](entities/ambient_generic.md) that does not loop, use the file name as it is written in the entity.
- Save the file as UTF-8. The case of the names does not matter.

A translation goes to `sound/captions_<language>.txt`, for example `sound/captions_german.txt`. It is used if `ui_language` has this value, and replaces the texts that it contains.

## Settings

`cl_subtitles 0` turns the subtitles off. The size follows `con_fontscale` and `hud_scale`.

The console shows the line of every wrong entry when a map is loaded. The files are read again with each map.
