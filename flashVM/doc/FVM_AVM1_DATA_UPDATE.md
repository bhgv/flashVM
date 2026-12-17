# fvm_avm1_data_update

[Русский](FVM_AVM1_DATA_UPDATE.ru.md) · [Data loads](AVM1_XML_DATA.md) · [Request sink](FVM_AVM1_SET_DATA_REQUEST.md)

Publish progress, HTTP status or a final response to a pending `XML`, `LoadVars` or
`NetStream`, `Sound` or `NetConnection` request. Include `flashvm/avm1_data.h` and link FlashVM.

```c
FVM_Result fvm_avm1_data_update(FVM_Context *context, FVM_Object *target,
                               unsigned long serial, unsigned int phase,
                               const void *bytes, size_t size);
```

`context` owns the pinned `target`. Pass the nonzero `serial` from the
request callback. Call from the context's owner thread after the request
callback returns. The phase determines the use of the last two arguments.

| Phase | bytes | size and effect |
| --- | --- | --- |
| [`FVM_AVM1_DATA_PROGRESS`](../include/flashvm/avm1_data.h#L13) | Null | Received byte count. Updates `getBytesLoaded()`. |
| [`FVM_AVM1_DATA_COMPLETE`](../include/flashvm/avm1_data.h#L14) | Borrowed body, null for an empty body | Body byte count. Updates final size and delivers UTF-8/WTF-8 text to `onData`. A body above 1 MiB or invalid text is delivered as a load failure. |
| [`FVM_AVM1_DATA_FAILED`](../include/flashvm/avm1_data.h#L15) | Null | Received byte count before failure. Delivers `undefined` to `onData`. |
| [`FVM_AVM1_DATA_HTTP_STATUS`](../include/flashvm/avm1_data.h#L16) | Null | HTTP status 100–599 or zero for an unknown status. In SWF 8 calls `onHTTPStatus` and keeps the serial pending for the result. |
| [`FVM_AVM1_DATA_CHUNK`](../include/flashvm/avm1_data.h#L17) | Borrowed consecutive nonempty bytes | For NetStream with [`FVM_AVM1_DATA_STREAM_BODY`](../include/flashvm/avm1_data.h#L22), copies a portion of the FLV and can deliver `NetStream.Play.Start`. For a streaming Sound it copies a portion of the MP3 and can start playback. Both can occur before response completion. |

Report [`FVM_AVM1_DATA_FINAL_URL`](../include/flashvm/avm1_data.h#L18) using the final counted location before
completion. NetStream and Sound retain it for checks that expose source data.
For a progressive video request with [`FVM_AVM1_DATA_MEDIA_POLICY`](../include/flashvm/avm1_data.h#L24), send
[`FVM_AVM1_DATA_MEDIA_POLICY_URL`](../include/flashvm/avm1_data.h#L19) in its place only if the final server's
policy has admitted reads by the requesting SWF origin. The URL must be a
nonempty HTTP(S) location with no embedded NUL. The VM copies it and rejects
duplicate location notifications for a progressive stream.
[Video pixel access](AVM1_NET_STREAM.md#read-progressive-video-pixels-in-as3)

For NetStream, COMPLETE carries the full binary FLV, including any previously
delivered chunks. FAILED reports the stream acquisition failure through its
status callback. [NetStream contract](AVM1_NET_STREAM.md). A Sound request delivers MP3 bytes. Its COMPLETE body includes any chunks already delivered for streaming. [Sound contract](AVM1_SOUND.md). A
NetConnection request delivers an AMF0 envelope. A failed AMF0 HTTP request
calls `NetConnection.onStatus()` with no arguments.
[Sound](AVM1_SOUND.md) · [AMF0 calls](AVM1_NET_REMOTING.md).

[`FVM_OK`](../include/flashvm/flashvm.h#L44) means that FlashVM applied the update. [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) means a
new request replaced the serial or its terminal update already ran.
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) means the context, destination, phase or byte view
failed validation. Allocation and callback errors can also propagate.
Terminal delivery consumes the serial before executing script. Callers may
release the buffer and unpin the destination after that call returns. This
function performs no transport I/O. Status and terminal updates can run
ActionScript synchronously. A new request queued by the status handler
invalidates the original serial.

[Declaration](../include/flashvm/avm1_data.h) · [Implementation](../src/standard/data/data_transport.cpp) · [Usage test](../tests/standard_xml_data.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM1_DATA_CHUNK` | macro / define | [include/flashvm/avm1_data.h:17](../include/flashvm/avm1_data.h#L17) |
| `FVM_AVM1_DATA_COMPLETE` | macro / define | [include/flashvm/avm1_data.h:14](../include/flashvm/avm1_data.h#L14) |
| `FVM_AVM1_DATA_FAILED` | macro / define | [include/flashvm/avm1_data.h:15](../include/flashvm/avm1_data.h#L15) |
| `FVM_AVM1_DATA_FINAL_URL` | macro / define | [include/flashvm/avm1_data.h:18](../include/flashvm/avm1_data.h#L18) |
| `FVM_AVM1_DATA_HTTP_STATUS` | macro / define | [include/flashvm/avm1_data.h:16](../include/flashvm/avm1_data.h#L16) |
| `FVM_AVM1_DATA_MEDIA_POLICY` | macro / define | [include/flashvm/avm1_data.h:24](../include/flashvm/avm1_data.h#L24) |
| `FVM_AVM1_DATA_MEDIA_POLICY_URL` | macro / define | [include/flashvm/avm1_data.h:19](../include/flashvm/avm1_data.h#L19) |
| `FVM_AVM1_DATA_PROGRESS` | macro / define | [include/flashvm/avm1_data.h:13](../include/flashvm/avm1_data.h#L13) |
| `FVM_AVM1_DATA_STREAM_BODY` | macro / define | [include/flashvm/avm1_data.h:22](../include/flashvm/avm1_data.h#L22) |
| `fvm_avm1_data_update` | function | [include/flashvm/avm1_data.h:137](../include/flashvm/avm1_data.h#L137) |
| `FVM_Context` | struct | [src/core/runtime.hpp:371](../src/core/runtime.hpp#L371) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:229](../src/core/runtime.hpp#L229) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
