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
settings. `setVolume()` takes 0–100 percent, and `setPan()`
takes −100 through 100. They adjust voices that are still in the mixer as
well as later starts. `duration` reports milliseconds in SWF 6–8, and
`position` reports the mixer's current source position in milliseconds.

A script in a separately loaded SWF resolves its own exports. An explicit
MovieClip target selects the library loaded into that clip. A Sound that
attached an export from a separately loaded dictionary keeps that attachment
across movie replacement or unload while the Sound is reachable. The desktop
mixer opens the audio device at the first linked playback when the parent was silent.

`getTransform()` returns a new object with the four stereo routing
percentages. Pass `setTransform()` the own fields to update. The mixer
combines these values with the volume when it prepares new samples.

Pass a MovieClip to `new Sound(track)` to control voices on that clip.
Sound objects targeting the same clip share volume and stereo routing.
The controls affect that clip's authored StartSound events and child timeline
PCM, as well as linked and external voices started by a Sound targeting the same
clip. The speaker matrix of an enclosing MovieClip acts on those voices after
the child's matrix. A change affects subsequent PCM from active voices in its
subtree. Root stream playback
uses its own controls, and the device keeps its accepted samples.
[Authored sound delivery](MOVIECLIP_SOUND.md)

| Field | Audio routing |
| --- | --- |
| `ll` | Left input to the left output |
| `lr` | Right input to the left output |
| `rl` | Left input to the right output |
| `rr` | Right input to the right output |

`stop("bell")` stops voices of that linkage. `stop()` on an untargeted
Sound stops the movie's audio. An explicit MovieClip argument selects its
library and limits either stop to active voices on that clip. Other Sound
objects can operate on those voices by targeting the same clip. A named stop
resolves the current library and cancels matching completion tickets. The same
numeric sound ID in a different dictionary keeps playing.

Set `bell.onSoundComplete` before calling `start()` to handle the end of
the latest playback, including all its repeats. The desktop player looks
for completion at owner safe points once the last PCM frame leaves the
device queue. It retains the Sound until delivery or cancellation. A stop
or a reset of the source or output queue cancels pending delivery.

The desktop player uses the native PCM mixer for linked PCM, ADPCM and MP3
assets when built with SDL audio. It sends independently decoded voices to
the native producer. The producer owns its PCM and never calls ActionScript.
Audio already accepted by the device is subject to its queue latency.
Muted and device-free builds still resolve exported sound names and duration.

## Load an external MP3 with SWF 6–8

Place `bell.mp3` next to the movie and attach the load handler before issuing
the request. Inside the handler, `this` refers to the Sound receiver.

```actionscript
var bell = new Sound();
bell.onLoad = function(ok) {
    if (ok) {
        this.start(0, 2);
    }
};
bell.loadSound("bell.mp3", false);
```

The desktop player resolves the URL through its resource policy. With
`--async-loads`, the owner loop continues running while a remote GET is
pending. The host can report the received byte count through
`getBytesLoaded()`. `getBytesTotal()` reports zero until the full response
arrives. A valid response updates `duration` and calls `onLoad(true)`.
A failed request or rejected MP3 calls `onLoad(false)`.

Use `bell.loadSound("bell.mp3", true)` to start one play as soon as the
decoder has a complete packet. A streaming host sends consecutive MP3 bytes
using [`FVM_AVM1_DATA_CHUNK`](../include/flashvm/avm1_data.h#L17) and completes the request with the full body.
If buffered samples run out, playback resumes from the same source position
when more data arrives. `onSoundComplete` waits for successful completion of
the response and consumption of the decoded audio. A host that only sends a
final response starts automatic playback after decoding that response.
[Embedding contract](FVM_AVM1_DATA_UPDATE.md).

Once loaded, `start()` can replay the decoded sample buffer with a new offset,
count and transform. Calling `stop()` on that receiver stops only its external
voices. During an accepted download it disables automatic playback. A newer accepted request replaces the source and fences stale responses.
Native voices own their copies and are independent of their source's lifetime.
The source is bounded to 16 MiB of file data and shares up to 64 MiB of retained
decoded data per context, or the configured context limit if smaller.

File MP3 uses the bundled Layer III decoder at the encoded sample rate with one
or two channels. The decoder skips optional ID3v2 and ID3v1 tags. Exposing tag
contents, gapless trim from metadata and transferring the live external source
between contexts remain open. The desktop mixer opens the audio device on
first external playback for a movie with no authored sound. When resource
loading is enabled, the desktop player prepares a mixer before starting a
root stream, so external sounds can share its queue. The `position` property
describes producer progress and can lead the audio reaching the device.

[External source and callbacks](../src/standard/linked_sound_external.cpp) ·
[File MP3 decoder](../src/swf/external_sound_pcm.cpp) ·
[PCM fixture](../tests/avm1_external_sound.cpp) · [HTTP playback test](../frontend/tests/external_mp3.py)

[Sound class and linkage](../src/standard/linked_sound.cpp) · [Completion delivery](../src/standard/linked_sound_completion.cpp) · [Desktop PCM test](../frontend/tests/linked_sound.py)

## Analyze the desktop mix from AS3

Pass a ByteArray to `SoundMixer.computeSpectrum(bytes, FFTMode, stretchFactor)`.
The call replaces the bytes with 256 floats for the left channel followed by
256 for the right, using the array's byte order. It sets `position` to zero.
`FFTMode = false` gives a waveform. With `true` the padded transform returns
the Player 9 logarithmic response. The default stretch factor of zero selects
every other result. One and two use contiguous results, and greater factors
repeat entries.

The desktop provider uses the last stereo samples accepted by the SDL
queue and converts them to the analysis sample rate of 44.1 kHz. A movie
with silent output starts with zero samples. The main movie can read a
mix of its own admitted timeline audio. If the producer may have mixed
unattributed input or audio from another movie, `areSoundsInaccessible()`
returns true and `computeSpectrum()` raises `SecurityError #2122` before
changing the array. The desktop holds that protection until it recreates
the producer. Per-source grants for externally loaded audio and mixed
movies remain in progress. The sampled window follows the software
queue rather than a device's exact presentation position.
[Spectrum binding](../src/avm2/library_spectrum.cpp) ·
[Desktop sample window](../frontend/common/audio_analysis.inc) ·
[SDL regression](../frontend/tests/sound_spectrum.py)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM1_DATA_CHUNK` | macro / define | [include/flashvm/avm1_data.h:17](../include/flashvm/avm1_data.h#L17) |
<!-- source-links:end -->
