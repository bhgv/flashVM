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
provider. With `--async-loads`, the desktop player
begins decoding when the host delivers the first complete video tag. Playback
waits at the last buffered timestamp if the next tag has yet to arrive.
The decoder uses the core bundled zlib ScreenVideo backend. The picture fills
the stage rectangle of the authored Video and `screen.width` and
`screen.height` report the source pixels. Use `screen.smoothing` to change
sampling.

| Operation | Behavior |
| --- | --- |
| `connection.connect(null)` | Opens a local connection. Returns `true` and can deliver `NetConnection.Connect.Success` to `onStatus`. A server URI returns `false` and delivers `NetConnection.Connect.Failed`. |
| `connection.connected` and `connection.uri` | Read-only connection state and null local server URI. |
| `connection.close()` | Stops playback and invalidates queued loads on its streams. A live connection delivers `NetConnection.Connect.Closed`. |
| `new NetStream(connection)` | Creates playback state bound to the local connection. The stream retains the connection. |
| `screen.attachVideo(stream)` | Displays that stream on the placed Video. Pass `null` to detach and clear the surface. The two objects retain their private attachment edges until detached or collected together. |
| `stream.play(url)` | Replaces the previous request and queues a GET. The first accepted video tag reports `NetStream.Play.Start`. Missing or rejected acquisition reports `NetStream.Play.StreamNotFound`. An unsupported or damaged video reports `NetStream.Play.Failed`. |
| `stream.pause(flag)` | Pass `true` to pause, `false` to resume, or omit the argument to toggle. |
| `stream.seek(seconds)` | Prepares decode from the preceding keyframe and reports `NetStream.Seek.Notify`. Out-of-range positions report `NetStream.Seek.InvalidTime`. The next owner polls display the resulting picture, including while paused. |
| `stream.close()` | Releases decoder and source data and fences late responses. Use the Video's `clear()` to remove its current picture. |
| `stream.time` | Committed playback time in seconds, updated at owner polls. |
| `stream.bytesLoaded` and `stream.bytesTotal` | Counted response progress and final source bytes. |
| `stream.bufferLength` | Seconds of retained video after the current timestamp. |

The last frame remains visible on natural completion, with
`NetStream.Play.Stop` delivered once. Each status object contains `code`
and `level`. Instances of the two classes are visible in SWF 6 and later.
This file playback path is available in SWF 7 and 8.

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

The current media format is FLV version 1 with constant-size ScreenVideo v1
pictures and a first keyframe. The limits are 16 MiB per body, 65,535 video
packets, eight decoded packets per owner turn and sixteen attached displays
per stream. FLV audio,
metadata callbacks, Sorenson Spark and VP6 FLV payloads, RTMP, publishing,
camera input and exact buffering and event parity remain open.

[Class bindings](../src/standard/connection/net_stream_class.cpp) ·
[Owner playback](../src/standard/connection/net_stream_playback.cpp) ·
[FLV packet index](../src/standard/connection/flv_playback.cpp) ·
[Verification](../tests/avm1_net_stream.cpp)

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
