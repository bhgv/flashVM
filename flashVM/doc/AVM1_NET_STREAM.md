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
| `stream.seek(seconds)` | Queues decode from the preceding keyframe. The owner polls present the resulting picture, including while paused, then report `NetStream.Seek.Notify`. Out-of-range positions report `NetStream.Seek.InvalidTime` and give the last available position in `details`, in seconds. |
| `stream.close()` | Releases decoder and source data and fences late responses. Use the Video's `clear()` to remove its current picture. |
| `stream.time` | Committed playback time in seconds, updated at owner polls. |
| `stream.bytesLoaded` and `stream.bytesTotal` | Counted response progress and final source bytes. |
| `stream.bufferLength` | Seconds of retained media after the current timestamp. |
| `stream.setBufferTime(seconds)` | Sets the requested buffer lead before the playhead starts or resumes. Its default is 0.1 seconds. A completed response can play the available data immediately. |
| `stream.bufferTime` | Read-only requested buffer lead in seconds. |
| `stream.onMetaData = function(info) { … }` | Receives the first recognized AMF0 metadata object or ECMA array. Its properties come from the FLV author. |

The first playable packet produces `NetStream.Play.Start`. Once the buffer
can sustain playback, the stream sends `NetStream.Buffer.Full`. A stall
after playback begins sends `NetStream.Buffer.Empty`, followed by
`NetStream.Buffer.Full` when more playable data arrives. Initial buffering
can show the first picture and deliver metadata before the playhead advances.

At natural completion, the successful download has been consumed and the
stream sends `NetStream.Buffer.Flush`, `NetStream.Play.Stop` and
`NetStream.Buffer.Empty` in that order. The last frame stays visible.
A handler that starts another source or seeks cancels the rest of the
previous completion sequence. Each status object contains `code` and
`level`. The two classes appear in SWF 6 and later, and this file playback
path is available in SWF 7 and 8.

An embedding host installs its existing [`fvm_avm1_set_data_request_ex`](../include/flashvm/avm1_data.h#L77)
sink. The sink pins its destination and later reports a raw FLV body at
[`fvm_avm1_data_update`](../include/flashvm/avm1_data.h#L94) with [`FVM_AVM1_DATA_COMPLETE`](../include/flashvm/avm1_data.h#L14) and the issued
serial on the same thread. The body is borrowed through the completion call.
The VM owns the retained copy. For a request with [`FVM_AVM1_DATA_STREAM_BODY`](../include/flashvm/avm1_data.h#L20),
the host can also deliver consecutive nonempty parts via [`FVM_AVM1_DATA_CHUNK`](../include/flashvm/avm1_data.h#L17).
The final completion carries the full body, including those parts. A
count-only progress update remains available. Poll [`fvm_avm1_poll_connections`](../include/flashvm/avm1_connections.h#L51) on the owner
during idle turns. The desktop loop already does this. A stream whose
attachment remains reachable stays live. Portable graph transfer of a live
stream and its local connection remains open.

For FLV version 1 the core uses its bundled zlib decoder for ScreenVideo v1
and supports mono or stereo PCM (native and little-endian), MP3 and the
8 kHz MP3 selector. A MEDIA build adds Sorenson Spark, VP6, VP6 with alpha,
ScreenVideo v2 and AAC when the supplied SDK provides those codecs. A video
track starts with a keyframe. An audio-only FLV plays without attaching Video.
Accompanying unsupported audio tags are skipped when video is playable. FLV
audio requires a host PCM output. Pause and seek stop the native voice and
reschedule from the new media position. A device can still drain already
mixed output.

Each stream retains up to 16 MiB of compressed input and up to 16 MiB of
decoded audio within its configured memory budget. At most 65,535 video
packets, eight video decodes per owner poll and sixteen attached displays are
supported. The owner submits at most 250 ms of PCM per slice, or at most
100 ms while the response is pending. RTMP, publishing, audio clip routing
and camera input are outside this file playback path.

The completed-file sequence is covered by the FlashVM playback regression
and by a preserved SWF 8 playback transcript. The seek fixture's harness
changed the ordering around `onMetaData` and `Buffer.Full`. FlashVM
delivers metadata before the playhead advances, as described in the
ActionScript 2.0 reference. Timing across original player releases still
requires direct measurement.
[ActionScript 2.0 reference](https://open-flash.github.io/mirrors/as2-language-reference/NetStream.html) ·
[Preserved playback transcript](https://github.com/ruffle-rs/ruffle/blob/4944d81dd75c5e3441b268772c6cb46d5dd3c313/tests/tests/swfs/avm1/netstream_play_flv/output.txt) ·
[Seek harness change](https://github.com/ruffle-rs/ruffle/commit/81740d09f73d7846921b32a01ab5d5f4414962f2)

[Class bindings](../src/standard/connection/net_stream_class.cpp) ·
[Owner playback](../src/standard/connection/net_stream_playback.cpp) ·
[FLV packet index](../src/standard/connection/flv_playback.cpp) ·
[Playback verification](../tests/avm1_net_stream.cpp) · [Audio verification](../tests/avm1_flv_audio.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM1_DATA_CHUNK` | macro / define | [include/flashvm/avm1_data.h:17](../include/flashvm/avm1_data.h#L17) |
| `FVM_AVM1_DATA_COMPLETE` | macro / define | [include/flashvm/avm1_data.h:14](../include/flashvm/avm1_data.h#L14) |
| `FVM_AVM1_DATA_STREAM_BODY` | macro / define | [include/flashvm/avm1_data.h:20](../include/flashvm/avm1_data.h#L20) |
| `fvm_avm1_data_update` | function | [include/flashvm/avm1_data.h:94](../include/flashvm/avm1_data.h#L94) |
| `fvm_avm1_poll_connections` | function | [include/flashvm/avm1_connections.h:51](../include/flashvm/avm1_connections.h#L51) |
| `fvm_avm1_set_data_request_ex` | function | [include/flashvm/avm1_data.h:77](../include/flashvm/avm1_data.h#L77) |
<!-- source-links:end -->
