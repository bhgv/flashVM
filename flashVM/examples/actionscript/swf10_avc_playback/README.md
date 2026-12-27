# Progressive AVC playback from ActionScript 3

[Русский](README.ru.md) · [NetStream architecture](../../../doc/AVM1_NET_STREAM.md) · [AVC guide](../../../doc/FLV_AVC_PLAYBACK.md)

Use the ordinary `NetConnection`, `NetStream` and `Video` objects to play a
local FLV carrying H.264 (AVC). The owner supplies the bytes through its
existing data-request callback. The same native implementation services the
interpreter and JIT; the application does not open a second media player.

## Build and run

Initialize the pinned FFmpeg checkout from the repository root:

```sh
git submodule update --init external/ffmpeg/upstream
mkdir -p build/avc-tutorial
cd build/avc-tutorial
cmake ../../flashVM -DFVM_DEFS_FILE="$PWD/../../flashVM/cmake/profiles/player-media.defs" \
  -DFVM_BUILD_TESTS=ON -DFVM_BUILD_DESKTOP_FRONTEND=OFF -DFVM_ENABLE_STYXRPC=OFF
cmake --build . --target flashvm_tests_avm2_avc_playback
```

The test also needs Python 3, Java and an existing pinned ASC checkout
(the [source fixture preparation](../../../tests/fixtures/avm2/swf10/prepare_asc.py)
can prepare it). An FFmpeg command-line encoder with `libx264` generates twelve
original color frames, including B pictures, in a temporary directory. It is
only the *fixture encoder*: the running VM uses its compiled, pinned SDK decoder.

From the build directory (substitute the actual ASC root for the placeholder):

```sh
python3 ../../flashVM/tests/fixtures/avc/run_generated.py \
  --ffmpeg ffmpeg --mode MEDIA --runner ./flashvm_tests_avm2_avc_playback \
  --asc /path/to/ruffle-asc \
  --source ../../flashVM/examples/actionscript/swf10_avc_playback/AVCPlaybackMovie.as
```

Expected trace for each interpreter/JIT run:

```text
request
start 7
stop 12 32 32
```

The harness delivers a partial response, holds the playhead at the buffered
end, supplies the terminal body, and checks the final rendered color and
native execution counts. The source-built SWF and FLV are temporary and are
not committed. A MEDIA build must actually have H.264 support; a NO_MEDIA
build rejects this codec explicitly.

## Read the code

[AVCPlaybackMovie.as](AVCPlaybackMovie.as) keeps the connection, stream and
Video alive on the document. `connect(null)` selects local playback; the
owner's URL/provider determines where bytes come from. `bufferTime=0.1`
requests 100 ms of buffered data; it is not an output latency guarantee.
`attachNetStream` binds a display, and `NetStatusEvent.NET_STATUS` reports
start, finish or a media error. The owner polls; the script does not read
the native decoder's internal pointers.

| API | Use |
| --- | --- |
| `NetConnection.connect(null)`, `NetStream.play` | Select a local source and request consecutive bytes. [Native stream](../../../src/standard/connection/net_stream.cpp) |
| `NetStream.bufferTime`, `bufferLength`, `seek` | Control the playback lead and position in seconds. [Timing](../../../src/standard/connection/net_stream_playback.cpp) |
| `NetStream.videoCodec`, `decodedFrames` | FLV codec 7 and number of successful decoder pictures. [AS3 bindings](../../../src/avm2/library_connections.cpp), [counters](../../../src/avm2/library_net_options.cpp) |
| `Video.attachNetStream`, `videoWidth`, `videoHeight` | Attach decoded pictures and read their dimensions. [Implementation](../../../src/avm2/library_video.cpp) |
| [`fvm_avm1_set_data_request_ex`](../../../include/flashvm/avm1_data.h#L81), [`fvm_avm1_data_update`](../../../include/flashvm/avm1_data.h#L137) | The host supplies ordered borrowed chunks and a complete response; FlashVM owns its retained copy. |
| [`fvm_avm1_poll_connections`](../../../include/flashvm/avm1_connections.h#L51) | Poll on the VM owner thread and deliver asynchronous script callbacks. |

Changing the AVC configuration midstream, an adaptive network source or
physical audio/video-device timing are not part of this fixture.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_data_update` | function | [include/flashvm/avm1_data.h:137](../../../include/flashvm/avm1_data.h#L137) |
| `fvm_avm1_poll_connections` | function | [include/flashvm/avm1_connections.h:51](../../../include/flashvm/avm1_connections.h#L51) |
| `fvm_avm1_set_data_request_ex` | function | [include/flashvm/avm1_data.h:81](../../../include/flashvm/avm1_data.h#L81) |
<!-- source-links:end -->
