# Publish audio from an AVM1 Microphone

[Русский](AVM1_MICROPHONE.ru.md) · [RTMP receive and publish](AVM1_NET_STREAM.md)

Microphone gives an SWF 6–8 script access to a capture source explicitly
granted by its host. The desktop player uses the source to send mono PCM
over a persistent RTMP or RTMPS stream. The same NetStream can publish
camera video and AMF0 data.

## Set up the Linux desktop player

Build the SDL2 desktop player with `FVM_PLAYER_RTMP_SESSIONS=ON`. Use
`flashvm_player --list-microphones` to obtain the SDL input names. Choose
one listed name or use `default` to grant the current default input. For
example, run a disk-root SWF with UseNetwork in FileAttributes.

```sh
flashvm_player --async-loads --rtmp-sessions --microphone default movie.swf
```

The player interprets `--mute` as an output setting. You can use it during
capture. To publish video together with sound, add `--camera /dev/video0`
and grant a compatible V4L2 capture device. The default application grant
allows numeric loopback. `--rtmp-endpoint` selects another exact application
when needed. A replacement root receives its own context and starts without
the original capture grant. [Endpoint setup](AVM1_NET_STREAM.md#receive-from-a-local-rtmp-application)

```actionscript
var mic = Microphone.get();
var connection = new NetConnection();
var stream;

if (mic != null) {
    mic.setRate(22);
    mic.setGain(50);
    connection.onStatus = function(info) {
        if (info.code == "NetConnection.Connect.Success") {
            stream = new NetStream(connection);
            stream.attachAudio(mic);
            stream.attachVideo(Camera.get());
            stream.onStatus = function(state) {
                trace(state.code);
            };
            stream.publish("demo", "live");
        }
    };
    connection.connect("rtmp://127.0.0.1:19350/live");
}
```

The script selects the granted source and sets its PCM rate and gain.
It creates a NetStream after the application accepts the connection and
attaches both sources before publishing. The player starts SDL capture
when the server confirms the publication. `attachAudio(null)` releases
the audio attachment and discards its pending audio in the transport.
Video may continue on the same stream. Use `close()` to end the stream or
`NetConnection.close()` to close the application.

## Controls and status

| Member | Behavior |
| --- | --- |
| `Microphone.get([index])`, `Microphone.names` | Index zero selects the one authorized source. Without a grant, `get()` returns null and `names` is empty. |
| `name`, `index`, `muted` | Host label, index zero, and capture availability. `Microphone.Unmuted` and `Microphone.Muted` go to `onStatus`. |
| `gain`, `setGain(value)` | Gain from 0 to 100. At 50 the samples retain their input amplitude. Gain is applied before signed 16-bit saturation. |
| `rate`, `setRate(kHz)` | Classic FLV PCM rates 5.512, 11.025, 22.05 or 44.1 kHz, exposed as 5, 11, 22 and 44. An 8 kHz request selects 11.025 kHz. The default is 11.025 kHz. |
| `activityLevel`, `silenceLevel`, `silenceTimeOut`, `setSilenceLevel(level[, milliseconds])` | The activity level is the gain-adjusted block peak on a 0–100 scale, or −1 without capture. The default activity threshold is 10 and the default quiet time is 2000 ms. Transitions invoke `onActivity(active)`. These controls report activity while PCM retains its sample timeline. |

Capture uses signed 16-bit mono samples. The SDL callback copies samples
into a ring that holds up to 250 ms. Its monotonic anchor is estimated from
block arrival and sample count. The VM owner sends bounded blocks with
timestamps relative to publication start. Camera timestamps use the same
monotonic clock at frame delivery. The Flash Player microphone settings panel
remains open.

The [RTMP test](../frontend/tests/rtmp_microphone.py) checks gain, PCM bytes,
sample timestamps, detachment and resume. With the Linux vivid test driver
it checks overlapping audio and video on the same message stream. Physical
input and output latency depend on the selected devices.

## Echo suppression

`mic.setUseEchoSuppression(true)` enables suppression for the current
capture source. `mic.useEchoSuppression` reports the setting and starts
at false. The SDL player compares microphone audio against up to 256 ms of
recent playback. When a captured block is highly correlated with the
playback, it smoothly reduces its amplitude by up to 12 dB before activity
measurement, publication and monitoring. Embedding hosts may read [the current request](FVM_AVM1_MICROPHONE_ECHO_REQUESTED.md) and supply already-played samples using [the C89 reference API](FVM_AVM1_MICROPHONE_FRAME_WITH_REFERENCE.md). PCM-only input provides no reference and the suppressor returns smoothly toward normal gain. This bounded gain suppressor is not full-duplex adaptive AEC. The AS3 capture fixture checks attenuation, release and disabling
with known PCM samples.
[Suppressor](../src/standard/microphone_echo.cpp) ·
[Capture assertions](../tests/reference/player9_capture_controls.inc)

An independent optional [FFT five-band isolation mode](MICROPHONE_SPECTRAL.md) transposes each fifth band to third. It is host-controlled, OFF by default, and not an adaptive AEC.

## Local monitoring in AS1/AS2 and AS3

After a capture grant call [`mic.setLoopBack()`](MICROPHONE_SET_LOOP_BACK.md)
or pass true. A streaming
audio output keeps capture active even without a publication.
In AS3, `mic.soundTransform` copies volume and the stereo matrix. Changes apply
to the playing voice. RTMP receives input gain without the local matrix.
Call `mic.setLoopBack(false)` to stop monitoring while keeping a publication.
A rate change or capture mute releases the current voice.
[Implementation](../src/standard/microphone_monitor.inc) ·
[Sample checks](../tests/reference/player9_monitor.inc)

## Embed a capture source

Include [avm1_microphone.h](../include/flashvm/avm1_microphone.h) and link
FlashVM. After standard installation, register a display name using
[`fvm_avm1_set_microphone_source`](FVM_AVM1_SET_MICROPHONE_SOURCE.md).
Poll [`fvm_avm1_microphone_rate`](FVM_AVM1_MICROPHONE_RATE.md) on the context
owner. Start or change the device when a sample rate is requested, then
deliver PCM with [`fvm_avm1_microphone_frame`](FVM_AVM1_MICROPHONE_FRAME.md).
The host owns the device, its callback and the PCM buffer. Cancel capture
when the requested rate returns to zero or the context closes.
[SDL capture implementation](../src/multimedia/audio/sdl_microphone.c)

Scope acquisition by movie URL — [fvm_avm2_set_camera_source_for_movie](AVM2_CAPTURE_GRANTS.md) · [fvm_avm2_set_microphone_source_for_movie](AVM2_CAPTURE_GRANTS.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_microphone_frame` | function | [include/flashvm/avm1_microphone.h:64](../include/flashvm/avm1_microphone.h#L64) |
| `fvm_avm1_microphone_rate` | function | [include/flashvm/avm1_microphone.h:51](../include/flashvm/avm1_microphone.h#L51) |
| `fvm_avm1_set_microphone_source` | function | [include/flashvm/avm1_microphone.h:27](../include/flashvm/avm1_microphone.h#L27) |
| `fvm_avm2_set_camera_source_for_movie` | function | [include/flashvm/avm1_camera.h:50](../include/flashvm/avm1_camera.h#L50) |
| `fvm_avm2_set_microphone_source_for_movie` | function | [include/flashvm/avm1_microphone.h:43](../include/flashvm/avm1_microphone.h#L43) |
<!-- source-links:end -->
