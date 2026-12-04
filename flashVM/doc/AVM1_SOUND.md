# Play a linked Sound from SWF 5–8

[Русский](AVM1_SOUND.ru.md) · [SWF sound mixer](SWF_SOUND_MIXER.md) · [SWF 1–8 compatibility](SWF8_ROADMAP.md)

In the authoring application, export a sound in the movie library with the
linkage name `bell`. To play it twice, put this script on a frame or in an
event handler.

```actionscript
var bell = new Sound();
bell.attachSound("bell");
bell.setVolume(60);
bell.setPan(-35);
bell.start(0, 2);
```

`attachSound()` resolves the linkage through the movie's sound dictionary.
It reads the duration but starts no playback. `start()` takes an offset in
seconds and a play count. Both parameters are optional and default to zero
seconds and one play. `getVolume()` and `getPan()` report the current
instance settings. `setVolume()` takes 0–100 percent, and `setPan()`
takes −100 through 100. They adjust voices that are still in the mixer as
well as later starts. `duration` reports milliseconds in SWF 6–8, and
`position` reports the mixer's current source position in milliseconds.

`stop("bell")` stops voices of that linkage. `stop()` on an untargeted
Sound stops the movie's audio. An explicit MovieClip argument selects its
library and limits stopping to the Sound instance's voices.

The desktop player uses the native PCM mixer for linked PCM, ADPCM and MP3
assets when built with SDL audio. It sends independently decoded voices to
the native producer. The producer owns its PCM and never calls ActionScript.
Audio already accepted by the device is subject to its queue latency.
Muted and device-free builds still resolve exported sound names and duration.

External MP3 loading, completion callbacks, transform matrices, clip-wide
transforms, child-movie audio sources and portable Sound instance state
remain open. The `position` property describes producer progress during
playback. It can lead the audio reaching the device.

[Sound class and linkage](../src/standard/linked_sound.cpp) · [Prepared voices](../src/swf/sound_voice.cpp) · [PCM test](../tests/avm1_linked_sound.cpp)
