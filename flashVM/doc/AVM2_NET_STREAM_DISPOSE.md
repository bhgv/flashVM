# NetStream.dispose (FP11.0 / SWF 13)

[Русский](AVM2_NET_STREAM_DISPOSE.ru.md) · [Tutorial](../examples/actionscript/swf13_net_stream_dispose/README.md) · [Playback](FLV_AVC_PLAYBACK.md)

## Syntax and lifetime

```actionscript
public function dispose():void
```

The receiver is a `flash.net.NetStream`. No arguments or return value.
Stop the playback, invalidate the old data request and release the current
decoded picture. In contrast to `close()`, which keeps the last ordinary
Video picture, `dispose()` clears that picture from every Video still
attached to this stream. On this implementation both operations clear the
native StageVideo planes. Neither operation removes ordinary Video objects
from the scene. The stream retains its connection and attachments and may
play again; repeated calls are safe.

```actionscript
var connection:NetConnection = new NetConnection();
connection.connect(null);
var stream:NetStream = new NetStream(connection);
var screen:Video = new Video(320, 240);
addChild(screen);
screen.attachNetStream(stream);
stream.play("clip.flv");
// Later, perhaps in a UI handler:
stream.dispose();
stream.play("another.flv");
```

The actual calling movie's SWF/profile determines availability; the
FP11.0 profile and SWF13 are required. The member is not added to AVM1.
A bound Function uses the same member admission and arity.

## Native host integration

[`fvm_avm2_net_stream_dispose`](../include/flashvm/avm2_net_stream.h#L27) in
the public C89 header is the same operation invoked by both AVM2 engines.
Pass the owner context and a retained native NetStream. Call only on the owner
thread outside collection or destruction. The function returns an error for
invalid handles; the native close path can deliver a connection-close event.
An allocation failure can leave some surfaces uncleared; retry is safe.
The C ABI does not depend on the guest's historical profile. See the
[shared implementation](../src/standard/connection/net_stream.cpp) and
[Video presentation path](../src/standard/connection/net_stream_video.cpp).

The test publishes a synthetic RGBA pixel through the normal native
presentation path; it checks actual bitmap storage, attachment identity,
pending transfer cancellation, reuse and host planes. It is not a decoder,
network-server or physical graphics-device test. Actual encoded media,
RTMP callbacks and mixed Loader-domain disposal remain separate coverage.

Source MP4 metadata — [fvm_avm2_net_stream_set_mp4_metadata](FVM_AVM2_NET_STREAM_SET_MP4_METADATA.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm2_net_stream_dispose` | function | [include/flashvm/avm2_net_stream.h:27](../include/flashvm/avm2_net_stream.h#L27) |
| `fvm_avm2_net_stream_set_mp4_metadata` | function | [include/flashvm/avm2_net_stream.h:44](../include/flashvm/avm2_net_stream.h#L44) |
<!-- source-links:end -->
