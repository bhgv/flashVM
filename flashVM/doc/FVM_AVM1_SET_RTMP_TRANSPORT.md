# fvm_avm1_set_rtmp_transport

[Русский](FVM_AVM1_SET_RTMP_TRANSPORT.ru.md) · [RTMP playback](AVM1_NET_STREAM.md)

Bind a host receiver that can retain one RTMP application connection
across plays. Include `flashvm/avm1_rtmp.h` and link FlashVM.

```c
FVM_Result fvm_avm1_set_rtmp_transport(FVM_Context *context,
    FVM_AVM1RTMPTransport transport, void *userdata);
```

Call on the owner thread before running the root SWF. `context` is borrowed.
`transport` is the synchronous enqueue callback. FlashVM borrows `userdata`
through the final callback or context destruction. With a null callback,
future plays use the extended data provider when available.

[`FVM_OK`](../include/flashvm/flashvm.h#L44) installs the binding. [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) indicates that a session
is live. Close it or revoke its grant before changing the binding.
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) indicates a null context, destruction or garbage
collection. Installation itself performs no media I/O.

The callback borrows an [`FVM_AVM1RTMPRequest`](../include/flashvm/avm1_rtmp.h#L52) during the call. A session is
a nonzero opaque ticket scoped to `context`. `play` identifies a receive
or publication attempt, or the transaction of an AMF0 call. `size` measures
bytes of `name`, with no terminator counted for text.

| `operation` | `play` | `name` | Host work |
| --- | --- | --- | --- |
| [`FVM_AVM1_RTMP_CONNECT`](../include/flashvm/avm1_rtmp.h#L14) | 0 | Admitted application URL | Open the application connection. |
| [`FVM_AVM1_RTMP_PLAY`](../include/flashvm/avm1_rtmp.h#L15) | Nonzero | Short stream name | Create a receive stream and start playback. |
| [`FVM_AVM1_RTMP_PLAY_LIVE`](../include/flashvm/avm1_rtmp.h#L25) | Nonzero | Short stream name | Request live playback with start −1. Ordinary PLAY uses −2 and allows recorded fallback. |
| [`FVM_AVM1_RTMP_STOP`](../include/flashvm/avm1_rtmp.h#L16) | Nonzero | Null | Cancel the play and retire the stream ID. |
| [`FVM_AVM1_RTMP_CLOSE`](../include/flashvm/avm1_rtmp.h#L17) | 0 | Null | Cancel the entire session and retire its streams. |
| [`FVM_AVM1_RTMP_CALL`](../include/flashvm/avm1_rtmp.h#L18) | Transaction or 0 | Encoded AMF0 command | Send an application call. Zero requests one-way delivery. |
| [`FVM_AVM1_RTMP_PUBLISH_LIVE`](../include/flashvm/avm1_rtmp.h#L19), [`FVM_AVM1_RTMP_PUBLISH_RECORD`](../include/flashvm/avm1_rtmp.h#L20), [`FVM_AVM1_RTMP_PUBLISH_APPEND`](../include/flashvm/avm1_rtmp.h#L21) | Nonzero | Short stream name | Create and publish one stream with the selected mode. |
| [`FVM_AVM1_RTMP_SEND_DATA`](../include/flashvm/avm1_rtmp.h#L22) | Nonzero | Timestamp and encoded AMF0 data | Send a data message on the active publication stream. |
| [`FVM_AVM1_RTMP_SEND_VIDEO`](../include/flashvm/avm1_rtmp.h#L23) | Nonzero | Timestamp and FLV video payload | Send a frame on the active publication stream. |
| [`FVM_AVM1_RTMP_SEND_AUDIO`](../include/flashvm/avm1_rtmp.h#L24) | Nonzero | Timestamp and FLV audio payload | Send a PCM block on the active publication stream. |
| [`FVM_AVM1_RTMP_STOP_AUDIO`](../include/flashvm/avm1_rtmp.h#L26) | Nonzero | Null | Discard pending audio for the stream and keep its publication open. |
| [`FVM_AVM1_RTMP_SEND_SHARED`](../include/flashvm/avm1_rtmp.h#L27) | 0 | SharedObject | Send the counted body of an RTMP SharedObject message (type 19, message stream 0). |

Outgoing data, video and audio start with a four-byte big-endian timestamp in
milliseconds from publication start. For CALL, copy the complete AMF0
command. Its transaction matches `play`, including zero. [`FVM_AVM1_RTMP_RPC_BASE`](../include/flashvm/avm1_rtmp.h#L46)
through [`FVM_AVM1_RTMP_RPC_LAST`](../include/flashvm/avm1_rtmp.h#L47) are reserved for these correlated calls.

Copy any request values needed by a worker before returning. Return [`FVM_OK`](../include/flashvm/flashvm.h#L44)
once the work is accepted. Complete queued operations on a worker and send
events to the context owner. Keep the enqueue callback free of network waits
and VM calls. Stop and close can arrive during garbage collection or context
destruction. Invalidate those tickets in the host queue immediately so
subsequent worker completions can be discarded. The callback never owns a
VM object or a context pin.

The API is available in the core. The Linux desktop implementation requires
the optional librtmp build. Use [`fvm_avm1_enable_local_rtmp`](FVM_AVM1_ENABLE_LOCAL_RTMP.md)
to grant the selected disk root loopback access after installing the callback.
The [desktop adapter](../frontend/common/player_impl/navigation_bindings.inc)
binds the transport before applying the grant. It delivers asynchronous
results via [`fvm_avm1_rtmp_update`](FVM_AVM1_RTMP_UPDATE.md).
[Implementation](../src/standard/connection/rtmp_session.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_enable_local_rtmp` | function | [include/flashvm/avm1_data.h:90](../include/flashvm/avm1_data.h#L90) |
| `FVM_AVM1_RTMP_CALL` | macro / define | [include/flashvm/avm1_rtmp.h:18](../include/flashvm/avm1_rtmp.h#L18) |
| `FVM_AVM1_RTMP_CLOSE` | macro / define | [include/flashvm/avm1_rtmp.h:17](../include/flashvm/avm1_rtmp.h#L17) |
| `FVM_AVM1_RTMP_CONNECT` | macro / define | [include/flashvm/avm1_rtmp.h:14](../include/flashvm/avm1_rtmp.h#L14) |
| `FVM_AVM1_RTMP_PLAY` | macro / define | [include/flashvm/avm1_rtmp.h:15](../include/flashvm/avm1_rtmp.h#L15) |
| `FVM_AVM1_RTMP_PLAY_LIVE` | macro / define | [include/flashvm/avm1_rtmp.h:25](../include/flashvm/avm1_rtmp.h#L25) |
| `FVM_AVM1_RTMP_PUBLISH_APPEND` | macro / define | [include/flashvm/avm1_rtmp.h:21](../include/flashvm/avm1_rtmp.h#L21) |
| `FVM_AVM1_RTMP_PUBLISH_LIVE` | macro / define | [include/flashvm/avm1_rtmp.h:19](../include/flashvm/avm1_rtmp.h#L19) |
| `FVM_AVM1_RTMP_PUBLISH_RECORD` | macro / define | [include/flashvm/avm1_rtmp.h:20](../include/flashvm/avm1_rtmp.h#L20) |
| `FVM_AVM1_RTMP_RPC_BASE` | macro / define | [include/flashvm/avm1_rtmp.h:46](../include/flashvm/avm1_rtmp.h#L46) |
| `FVM_AVM1_RTMP_RPC_LAST` | macro / define | [include/flashvm/avm1_rtmp.h:47](../include/flashvm/avm1_rtmp.h#L47) |
| `FVM_AVM1_RTMP_SEND_AUDIO` | macro / define | [include/flashvm/avm1_rtmp.h:24](../include/flashvm/avm1_rtmp.h#L24) |
| `FVM_AVM1_RTMP_SEND_DATA` | macro / define | [include/flashvm/avm1_rtmp.h:22](../include/flashvm/avm1_rtmp.h#L22) |
| `FVM_AVM1_RTMP_SEND_SHARED` | macro / define | [include/flashvm/avm1_rtmp.h:27](../include/flashvm/avm1_rtmp.h#L27) |
| `FVM_AVM1_RTMP_SEND_VIDEO` | macro / define | [include/flashvm/avm1_rtmp.h:23](../include/flashvm/avm1_rtmp.h#L23) |
| `FVM_AVM1_RTMP_STOP` | macro / define | [include/flashvm/avm1_rtmp.h:16](../include/flashvm/avm1_rtmp.h#L16) |
| `FVM_AVM1_RTMP_STOP_AUDIO` | macro / define | [include/flashvm/avm1_rtmp.h:26](../include/flashvm/avm1_rtmp.h#L26) |
| `fvm_avm1_rtmp_update` | function | [include/flashvm/avm1_rtmp.h:84](../include/flashvm/avm1_rtmp.h#L84) |
| `fvm_avm1_set_rtmp_transport` | function | [include/flashvm/avm1_rtmp.h:75](../include/flashvm/avm1_rtmp.h#L75) |
| `FVM_AVM1RTMPRequest` | struct | [include/flashvm/avm1_rtmp.h:52](../include/flashvm/avm1_rtmp.h#L52) |
| `FVM_AVM1RTMPTransport` | callback typedef | [include/flashvm/avm1_rtmp.h:68](../include/flashvm/avm1_rtmp.h#L68) |
| `FVM_Context` | struct | [src/core/runtime.hpp:371](../src/core/runtime.hpp#L371) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
