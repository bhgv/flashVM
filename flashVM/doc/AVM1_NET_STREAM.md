# Play a local or HTTP FLV with AVM1

[Русский](AVM1_NET_STREAM.ru.md) · [Embedded Video](AVM1_VIDEO.md) · [SWF 1–8 compatibility](SWF8_ROADMAP.md)

Place an empty Video on the timeline and name it `screen`. Put a ScreenVideo
v1 FLV file named `demo.flv` next to the SWF. In a SWF 7 or 8 frame script,
open a local connection and attach a stream to that display.

```actionscript
var connection = new NetConnection();
connection.connect(null);
var stream = new NetStream(connection);
screen.attachVideo(stream);
stream.onStatus = function(info) {
    trace(info.code);
};
stream.play("demo.flv");
```

Run `flashvm_player --loads 2 movie.swf`. The two loads cover the SWF
and its FLV file. The desktop player resolves the URL through its normal
resource policy.
The same call accepts an HTTP or HTTPS source in builds with the corresponding
provider. With `--async-loads`, the desktop player can show the first
decoded picture while the HTTP response is pending. The playhead holds
while the buffered media is shorter than the requested lead, or when it
reaches the last buffered timestamp and more data is still expected. The
picture fills the authored Video rectangle. The values of `screen.width`
and `screen.height` are dimensions of the decoded source in pixels.
Use `screen.smoothing` to change sampling.

| Operation | Behavior |
| --- | --- |
| `connection.connect(null)` | Opens a local connection. Returns `true` and can deliver `NetConnection.Connect.Success` to `onStatus`. Use the null form for this file playback path. |
| `connection.connected` and `connection.uri` | Read-only connection state and null local server URI. |
| `connection.close()` | Stops playback and invalidates queued loads on its streams. A live connection delivers `NetConnection.Connect.Closed`. |
| `new NetStream(connection)` | Creates playback state bound to the local connection. The stream retains the connection. |
| `screen.attachVideo(stream)` | Displays that stream on the placed Video. Pass `null` to detach and clear the surface. The two objects retain their private attachment edges until detached or collected together. |
| `stream.play(url)` | Replaces the previous request and queues a GET. The first accepted audio or video packet reports `NetStream.Play.Start`. Missing or rejected acquisition reports `NetStream.Play.StreamNotFound`. An unsupported or damaged stream reports `NetStream.Play.Failed`. |
| `stream.pause(flag)` | Pass `true` to pause, `false` to resume, or omit the argument to toggle. |
| `stream.seek(seconds)` | Queues a seek to the preceding video keyframe, including while paused. The SWF 8 profile reports `NetStream.Seek.Notify` before committing the new picture and time. The SWF 7 profile applies a successful seek silently. Out-of-range positions report `NetStream.Seek.InvalidTime` and give the last available position in `details`, in seconds. |
| `stream.close()` | Releases decoder and source data and fences late responses. Use the Video's `clear()` to remove its current picture. |
| `stream.time` | Committed playback time in seconds, updated at owner polls. |
| `stream.bytesLoaded` and `stream.bytesTotal` | Counted response progress and final source bytes. |
| `stream.bufferLength` | Seconds of retained media after the current timestamp. The buffer length is zero during `NetStream.Seek.Notify`. |
| `stream.setBufferTime(seconds)` | Sets the requested buffer lead before the playhead starts or resumes. Its default is 0.1 seconds. A completed response can play the available data immediately. |
| `stream.bufferTime` | Read-only requested buffer lead in seconds. |
| `stream.onMetaData = function(info) { … }` | Receives the first recognized AMF0 metadata object or ECMA array once media is ready to advance. An early seek can skip this callback. Rewinding to zero in the SWF 8 profile delivers the initial metadata again when available. |

The first playable packet produces `NetStream.Play.Start`. Initial buffering
can show the first picture before the playhead advances. Metadata is available
before the initial `NetStream.Buffer.Full` when the FLV carries it up front.
Buffer reports sample playback about once per second. During a stall,
`NetStream.Buffer.Empty` and the succeeding `NetStream.Buffer.Full` can arrive
in the same report. After a seek while paused, resuming a previously full
stream reports the rebuilt buffer and the next live report can include both
transitions.

At natural completion, `NetStream.Play.Stop` follows consumption of the
media and the last picture stays visible. The final buffer report follows
`Play.Stop`. The SWF 7 profile reports `NetStream.Buffer.Empty`. The SWF 8
profile can also report `NetStream.Buffer.Flush` while a completed response
drains and at the final report. A clip shorter than the requested lead can
finish without `Buffer.Full`. Its final status is `Buffer.Empty` in the
SWF 7 profile and `Buffer.Flush` in the SWF 8 profile. Each status object
contains `code` and `level`. A handler that replaces the source or queues
a seek cancels the rest of the previous report.

An embedding host installs its existing [`fvm_avm1_set_data_request_ex`](../include/flashvm/avm1_data.h#L81)
sink. The sink pins its destination and later reports a raw FLV body at
[`fvm_avm1_data_update`](../include/flashvm/avm1_data.h#L137) with [`FVM_AVM1_DATA_COMPLETE`](../include/flashvm/avm1_data.h#L14) and the issued
serial on the same thread. The body is borrowed through the completion call.
The VM owns the retained copy. For a request with [`FVM_AVM1_DATA_STREAM_BODY`](../include/flashvm/avm1_data.h#L22),
the host can also deliver consecutive nonempty parts via [`FVM_AVM1_DATA_CHUNK`](../include/flashvm/avm1_data.h#L17).
The final completion carries the full body, including those parts. A
count-only progress update remains available. Poll [`fvm_avm1_poll_connections`](../include/flashvm/avm1_connections.h#L51) on the owner
during idle turns. The desktop loop already does this. A stream whose
attachment remains reachable stays live. Portable graph transfer of a live
stream and its local connection remains open.

For FLV version 1 the core uses its bundled zlib decoder for ScreenVideo v1
and supports mono or stereo PCM (native and little-endian), SWF ADPCM, MP3
and the 8 kHz MP3 selector. ADPCM tags carry no sample count. The decoder
counts all complete sample codes in each encoded tag. A MEDIA build adds Sorenson Spark, VP6, VP6 with alpha,
ScreenVideo v2, AAC, H.264 (AVC) and mono Nellymoser when the SDK supplies those decoders.
See [progressive AVC timing and limits](FLV_AVC_PLAYBACK.md).
The Nellymoser selectors for 8 and 16 kHz override the descriptor rate.
The generic selector keeps that rate. Each Nellymoser tag holds at most 32
complete blocks of 64 bytes.
A video track starts with a keyframe. An audio-only FLV plays without attaching Video.
Accompanying unsupported audio tags are skipped when video is playable. FLV
audio requires a host PCM output. Pause and seek stop the native voice and
reschedule from the new media position. A device can still drain already
mixed output.

For a progressive FLV with both tracks decoded, the playhead and new audio
slices stop at the shorter buffered track. Pending PCM up to that limit can
finish while the playhead is held. At EOF the longer track can finish.
In mixed playback the audio scheduler uses the shared media clock to
recover from delays beyond 50 ms, and `NetStream.Play.Stop` follows retirement
of the final host voice. These rules operate on submitted PCM. The audio
device can still have queued samples.
[Mixed-track and hold tests](../tests/avm1_flv_audio.cpp) ·
[Desktop SDL output test](../frontend/tests/progressive_flv.py) ·
[Timestamped A/V test](../frontend/tests/netstream_av_sync.py)

Each stream retains up to 16 MiB of compressed input and up to 16 MiB of
decoded audio within its configured memory budget. At most 65,535 video
packets, eight video decodes per owner poll and sixteen attached displays are
supported. For mixed playback the desktop mixer adds PCM to the same
voice as its lead drops below 100 ms. It queues up to 200 ms, bounded by the
common buffer while the response is pending. Refill preserves the audio
resampler phase and releases the consumed sample prefix. An audio-only file
or a host with the original sound callback uses the slice path with 100 ms
while loading or playing with video and up to 250 ms for audio-only playback
after EOF. Publishing, audio clip routing and camera input remain separate.

## Compare playback with Macromedia Flash Player

The reference runs use the Windows projectors 7.0.19.0 and 8.0.22.0 under
Wine. The test serves a generated SWF and ScreenVideo FLV over loopback HTTP
and receives the callback trace from the SWF. Eight scenarios cover a complete
response, a clip shorter than the buffer lead, a seek during playback, seeks
while paused before and after the first refill, rewinds to zero at both
stages, and two HTTP stalls. FlashVM
selects the notification profile using the version of the SWF that calls
`play()`. The 8.0.22.0 projector also emitted `Buffer.Flush` for SWF 7 content
in the cross-version probe.

With a running Wine display and the 8.0.22.0 projector available, run this
command from the repository root to reproduce the stall trace.

```sh
python3 flashVM/frontend/tests/netstream_reference.py 8 stall --check --command wine /path/to/SAFlashPlayer.exe
```

The check compares callback order, status levels, metadata and the held seek
position. Repeated `Buffer.Flush` reports and the final EOF sample can vary
with the owner poll and the amount of buffered video. The trace includes
unrounded samples for inspection. CTest runs the scenarios in interpreter and
JIT modes with the FlashVM desktop player.

The timestamped A/V test schedules four ScreenVideo color changes and PCM
pulses 400 ms apart. It records the visible colors with `BitmapData.draw`
and checks the actual sample positions in desktop SDL or projector PCM.
For the projector, use a running Wine display and capture 48 kHz stereo
signed 16-bit little-endian PCM to a file from a paced output. Pass that
file before the reference player command.

```sh
python3 flashVM/frontend/tests/netstream_av_sync.py --capture /path/to/capture.s16 \
  --reference wine /path/to/SAFlashPlayer.exe
```

One run with 8.0.22.0 under Wine and paced ALSA capture retained all three
400 ms PCM intervals. The change in the offset between displayed colors and
PCM markers stayed within 32 ms of the first marker. These measurements
cover relative timing. Physical-device output latency still needs measurement.
[Trace test](../frontend/tests/netstream_reference.py) ·
[A/V test](../frontend/tests/netstream_av_sync.py) ·
[ActionScript 2.0 reference](https://open-flash.github.io/mirrors/as2-language-reference/NetStream.html) ·
[Archived Windows projectors](https://archive.org/details/standaloneflashplayers)

[Class bindings](../src/standard/connection/net_stream_class.cpp) ·
[Owner playback](../src/standard/connection/net_stream_playback.cpp) ·
[FLV packet index](../src/standard/connection/flv_playback.cpp) ·
[Playback verification](../tests/avm1_net_stream.cpp) · [Audio verification](../tests/avm1_flv_audio.cpp) · [FLV ADPCM decoding](../src/standard/connection/flv_audio_pcm.cpp) · [Nellymoser decoding](../src/standard/connection/flv_audio_nellymoser.cpp)

## Read progressive video pixels in AS3

`NetStream.checkPolicyFile` defaults to false. Set it before `play()` if
the calling SWF needs to draw a cross-domain FLV into a `BitmapData`.
The request retains the value at `play()`. The built-in HTTP transport
applies its normal data policy during redirects. It reports a pixel
grant only when the final server returned an applicable master policy
and supplied the media from the same authorized network peer.

The renderer checks the actual video surface as it samples pixels, including
inside a display subtree. Same-origin access requires the final media
location. Cross-origin access requires the grant for the requesting SWF
domain. A refused AS3 draw raises `SecurityError #2123` and leaves the
destination pixels intact. The desktop reports the final URL on transfer
completion, so display playback can start before sampling is admitted.
Closing or replacing the stream invalidates the provenance of any remaining
frame. Custom providers must report the final URL through
[`fvm_avm1_data_update`](FVM_AVM1_DATA_UPDATE.md).

RTMP does not use this flag. Access to RTMP pixels through server-provided
sample access controls remains open.
[Owner policy](../src/standard/connection/net_video_access.cpp) ·
[AS3 fixture](../tests/fixtures/avm2/demo/Player9VideoPolicyMovie.as)

## Receive from a local RTMP application

On Linux, build with `FVM_PLAYER_RTMP_SESSIONS=ON`, an HTTP loader
(`FVM_PLAYER_HTTP=ON` or `FVM_PLAYER_SOCKET_HTTP=ON`), and the [bundled librtmp sources](../../external/README.md). Launch an originally local
SWF 8 with UseNetwork in FileAttributes.

```sh
flashvm_player --async-loads --rtmp-sessions movie.swf
```

`NetConnection.connect()` opens the application session. Start a play after
`NetConnection.Connect.Success`. When the server ends the play, the stream
drains buffered media and releases its stream ID. `NetStream.close()` also
releases the stream. Another `play()` uses the same application connection.
Each connection has one active receive stream. `NetConnection.close()`
releases the whole session. A server disconnect reports a connection failure
or close according to whether the session had opened.

```actionscript
var connection = new NetConnection();
var stream;
connection.onStatus = function(info) {
    if (info.code == "NetConnection.Connect.Success") {
        stream = new NetStream(connection);
        screen.attachVideo(stream);
        stream.play("demo");
    }
};
connection.connect("rtmp://127.0.0.1:19350/live");
```

`screen` is the timeline instance of Video that displays the FLV. A second
play can be issued from its `NetStream.Play.Stop` handler. Use
`--rtmp-endpoint rtmp://host:port/app` to grant an exact application instead
of the default numeric loopback address. RTMP receive supports audio,
video and FLV data packets. The [loopback test](../frontend/tests/rtmp_sessions.py)
plays two names and verifies that the server accepts one TCP connection.
[Transport setup](FVM_AVM1_SET_RTMP_TRANSPORT.md) ·
[Delivering events](FVM_AVM1_RTMP_UPDATE.md)

### Explicit IPv6 and RTMPS applications

Pass a bracketed IPv6 literal or a DNS name in the exact application grant.
Use the same address in the SWF's `connect()` call. For `rtmps://`, build
with `FVM_PLAYER_RTMP_SESSIONS=ON` and `FVM_PLAYER_RTMP_TLS=ON` with
OpenSSL 1.1.1 or later. The player verifies the certificate chain and the
DNS name or IP address before exchanging RTMP messages over TLS 1.2 or
later. The system trust store is used by default. `--http-ca-file` selects
an explicit PEM trust bundle for the network run.

```sh
flashvm_player --async-loads --rtmp-sessions --rtmp-endpoint 'rtmp://[::1]:19350/live' movie.swf
flashvm_player --async-loads --rtmp-sessions --rtmp-endpoint rtmps://media.example:19351/live movie.swf
```

`NetConnection.call()` can send AMF0 calls on the same connection. `FCSubscribe`
and `FCUnsubscribe` requests take a stream name. A server that implements
them can notify the script through `onFCSubscribe` and `onFCUnsubscribe`.
[RTMP calls](AVM1_NET_REMOTING.md#persistent-rtmp-calls) ·
[Endpoint and command test](../frontend/tests/rtmp_commands.py)

### Publish camera frames and AMF0 data

Run the local SWF with `flashvm_player --async-loads --rtmp-sessions --camera /dev/video0 movie.swf`
to grant one Linux V4L2 capture device in addition to the RTMP application.
After `NetConnection.Connect.Success`, create a NetStream whose source is
`Camera.get()`. `NetStream.publish("camera", "live")` opens publication on
that connection. The modes `record` and `append` also send the corresponding
mode to the server. `NetStream.Publish.Start` confirms acceptance.

```actionscript
var connection = new NetConnection();
var outgoing;
connection.onStatus = function(info) {
    if (info.code == "NetConnection.Connect.Success") {
        outgoing = new NetStream(connection);
        outgoing.attachVideo(Camera.get());
        outgoing.onStatus = function(report) {
            if (report.code == "NetStream.Publish.Start") {
                outgoing.send("ready", "camera");
            }
        };
        outgoing.publish("camera", "live");
    }
};
connection.connect("rtmp://127.0.0.1:19350/live");
```

In AVM1 each accepted camera frame of up to 1024 by 1024 pixels is encoded as a
ScreenVideo keyframe with a timestamp relative to publication start. The
bounded worker queue can drop frames when full. A data-only publisher can
omit `--camera` and `attachVideo`. `publish(false)` or `close()` retires the
stream ID. The application session stays available.

Grant an input with `--microphone default` or an explicit SDL device name
to include mono PCM. Attach `Microphone.get()` with `NetStream.attachAudio`
and the camera with `NetStream.attachVideo` before publishing. Both tracks
use the publication time base. `attachAudio(null)` stops sound from that
source while the camera remains attached.
[Microphone setup](AVM1_MICROPHONE.md) · [Camera setup](AVM1_CAMERA.md) ·
[Publication test](../frontend/tests/rtmp_microphone.py)

### Legacy curl transfer

Build the player with `FVM_PLAYER_HTTP=ON` and
`FVM_PLAYER_RTMP_LOOPBACK=ON`. The latter option is off by default. Use a
thread-safe libcurl with RTMP support, and check that `flashvm_player
--version` reports `rtmp_loopback=yes`. Launch an originally local SWF 8
from disk with `flashvm_player --async-loads --loads 2 movie.swf`. The movie
must request UseNetwork in FileAttributes.

```actionscript
var connection = new NetConnection();
connection.onStatus = function(info) {
    trace(info.code);
};
if (connection.connect("rtmp://127.0.0.1:19350/live")) {
    var stream = new NetStream(connection);
    screen.attachVideo(stream);
    stream.play("demo");
}
```

This profile stages the address in `connect()`. Call `play()` afterwards to
open the transfer. `isConnected` remains false and no success event is sent
until a playable FLV packet arrives from the RTMP server. The first accepted
packet reports `NetConnection.Connect.Success`. A refused or failed startup
reports `NetConnection.Connect.Failed`. At successful transport EOF the
connection reports `NetConnection.Connect.Closed`; buffered media finishes
on the stream. Each admitted connection drives one transfer at a time
and admits another play after the preceding transfer finishes. Calling
`play()` again on the same stream retires the confirmed transfer first.
Its close handler runs before a replacement request is queued.

The default grant uses the explicit numeric address `127.0.0.1`. To allow
one other application for the local film, give the player its exact address.

```sh
flashvm_player --async-loads --loads 2 --rtmp-endpoint rtmp://media.example:1935/live movie.swf
```

In the SWF, pass the same application address to `connect()`. The optional
grant accepts a DNS or IPv4 address and replaces the default loopback grant
for this run. The same origin, UseNetwork and original disk-root requirements
apply. Use a TCP port from 1024 through 65535 and one application and stream
name. A name contains up to 127 bytes
from ASCII letters, digits, dot, underscore and hyphen. The worker uses no
proxy or redirects. The FLV member is bounded to 16 MiB, with CURL connect
and total budgets of 10 and 30 seconds. Cancellation is cooperative. A
linked transport can wait for its current operation to return before it
leaves the worker. A local RTMP feed must deliver a codec available in the
player, as with HTTP FLV.

[Loopback opt-in](FVM_AVM1_ENABLE_LOCAL_RTMP.md) · [Exact endpoint API](FVM_AVM1_ENABLE_RTMP_ENDPOINT.md) ·
[Worker](../frontend/common/rtmp.c) · [FFmpeg loopback check](../frontend/tests/rtmp_loopback.py)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM1_DATA_CHUNK` | macro / define | [include/flashvm/avm1_data.h:17](../include/flashvm/avm1_data.h#L17) |
| `FVM_AVM1_DATA_COMPLETE` | macro / define | [include/flashvm/avm1_data.h:14](../include/flashvm/avm1_data.h#L14) |
| `FVM_AVM1_DATA_STREAM_BODY` | macro / define | [include/flashvm/avm1_data.h:22](../include/flashvm/avm1_data.h#L22) |
| `fvm_avm1_data_update` | function | [include/flashvm/avm1_data.h:137](../include/flashvm/avm1_data.h#L137) |
| `fvm_avm1_poll_connections` | function | [include/flashvm/avm1_connections.h:51](../include/flashvm/avm1_connections.h#L51) |
| `fvm_avm1_set_data_request_ex` | function | [include/flashvm/avm1_data.h:81](../include/flashvm/avm1_data.h#L81) |
<!-- source-links:end -->
