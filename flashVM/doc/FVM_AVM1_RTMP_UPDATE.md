# fvm_avm1_rtmp_update

[Русский](FVM_AVM1_RTMP_UPDATE.ru.md) · [Transport setup](FVM_AVM1_SET_RTMP_TRANSPORT.md) · [RTMP playback](AVM1_NET_STREAM.md)

Deliver an event from a persistent RTMP receiver. Include
`flashvm/avm1_rtmp.h` and link FlashVM.

```c
FVM_Result fvm_avm1_rtmp_update(FVM_Context *context, unsigned long session,
    unsigned long play, unsigned int event, const void *bytes, size_t size);
```

Call from the owner thread, outside the transport callback. `context` and
`bytes` are borrowed for this call. Copy worker results into an owner-thread
queue and keep their storage alive until delivery returns. `session` is the
nonzero ticket from the request. `play` is zero for a session event, the
matching ticket for a receive or publication event, and the transaction
number for a correlated call response.

| `event` | Scope | Meaning |
| --- | --- | --- |
| [`FVM_AVM1_RTMP_OPENED`](../include/flashvm/avm1_rtmp.h#L29) | Session | The server accepted the application. |
| [`FVM_AVM1_RTMP_CONNECT_FAILED`](../include/flashvm/avm1_rtmp.h#L30) | Session | The application failed to open. |
| [`FVM_AVM1_RTMP_CLOSED`](../include/flashvm/avm1_rtmp.h#L31) | Session | The transport lost the open connection. |
| [`FVM_AVM1_RTMP_DATA`](../include/flashvm/avm1_rtmp.h#L32) | Play | The next contiguous portion of a single FLV byte stream, starting with its header. |
| [`FVM_AVM1_RTMP_EOF`](../include/flashvm/avm1_rtmp.h#L33) | Play | The server ended the play and the application connection can receive a new play. |
| [`FVM_AVM1_RTMP_PLAY_FAILED`](../include/flashvm/avm1_rtmp.h#L34) | Play | The play failed while the transport retained the application. |
| [`FVM_AVM1_RTMP_CALL_RESULT`](../include/flashvm/avm1_rtmp.h#L35) or [`FVM_AVM1_RTMP_CALL_ERROR`](../include/flashvm/avm1_rtmp.h#L36) | Call | Complete the call with a value for its responder. |
| [`FVM_AVM1_RTMP_SUBSCRIBED`](../include/flashvm/avm1_rtmp.h#L37) or [`FVM_AVM1_RTMP_UNSUBSCRIBED`](../include/flashvm/avm1_rtmp.h#L38) | Session | Deliver a server subscription status value. |
| [`FVM_AVM1_RTMP_PUBLISH_STARTED`](../include/flashvm/avm1_rtmp.h#L39) | Publication | The server accepted the publishing stream. |
| [`FVM_AVM1_RTMP_PUBLISH_FAILED`](../include/flashvm/avm1_rtmp.h#L40) or [`FVM_AVM1_RTMP_PUBLISH_BAD_NAME`](../include/flashvm/avm1_rtmp.h#L41) | Publication | The server or transport refused the publication. |
| [`FVM_AVM1_RTMP_SHARED`](../include/flashvm/avm1_rtmp.h#L42) | Session | Pass the complete type 19 body. |
| [`FVM_AVM1_RTMP_SHARED_FLEX`](../include/flashvm/avm1_rtmp.h#L43) | Session | Pass the complete type 16 body including the leading zero. |

For [`FVM_AVM1_RTMP_DATA`](../include/flashvm/avm1_rtmp.h#L32), pass non-null `bytes` and a positive `size` in
bytes. For call and subscription events pass the AMF0 value bytes or null
and zero for an undefined value. Use the transaction as `play` for calls.
For events carrying status alone pass null and zero. Deliver session open before
media, data in wire order and one terminal event for each completed play.
FlashVM enforces the FLV input and decoder budgets and borrows no storage on
return. Closing the grant or context invalidates pending tickets.

For a SharedObject event, pass `play = 0` and the entire body within [`FVM_AVM1_RTMP_MAX_COMMAND`](../include/flashvm/avm1_rtmp.h#L45). A message for a retired subscription or an invalid body returns [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) and leaves data unchanged.

[`FVM_OK`](../include/flashvm/flashvm.h#L44) indicates that the event was handled. [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) indicates
a stale ticket or a repeated open. Discard that result from the queue.
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) indicates a wrong argument combination or a context
that is null, being destroyed or collecting garbage. Allocation and
script callback errors propagate to the caller. Delivery can call script
status handlers synchronously. A handler can close or start a new play,
so the host must validate queued tickets before subsequent delivery.

The [desktop owner pump](../frontend/linux/rtmp_sessions.c) forwards queued
payloads through this API and releases each queue item after delivery.
[Implementation](../src/standard/connection/rtmp_session.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM1_RTMP_CALL_ERROR` | macro / define | [include/flashvm/avm1_rtmp.h:36](../include/flashvm/avm1_rtmp.h#L36) |
| `FVM_AVM1_RTMP_CALL_RESULT` | macro / define | [include/flashvm/avm1_rtmp.h:35](../include/flashvm/avm1_rtmp.h#L35) |
| `FVM_AVM1_RTMP_CLOSED` | macro / define | [include/flashvm/avm1_rtmp.h:31](../include/flashvm/avm1_rtmp.h#L31) |
| `FVM_AVM1_RTMP_CONNECT_FAILED` | macro / define | [include/flashvm/avm1_rtmp.h:30](../include/flashvm/avm1_rtmp.h#L30) |
| `FVM_AVM1_RTMP_DATA` | macro / define | [include/flashvm/avm1_rtmp.h:32](../include/flashvm/avm1_rtmp.h#L32) |
| `FVM_AVM1_RTMP_EOF` | macro / define | [include/flashvm/avm1_rtmp.h:33](../include/flashvm/avm1_rtmp.h#L33) |
| `FVM_AVM1_RTMP_MAX_COMMAND` | macro / define | [include/flashvm/avm1_rtmp.h:45](../include/flashvm/avm1_rtmp.h#L45) |
| `FVM_AVM1_RTMP_OPENED` | macro / define | [include/flashvm/avm1_rtmp.h:29](../include/flashvm/avm1_rtmp.h#L29) |
| `FVM_AVM1_RTMP_PLAY_FAILED` | macro / define | [include/flashvm/avm1_rtmp.h:34](../include/flashvm/avm1_rtmp.h#L34) |
| `FVM_AVM1_RTMP_PUBLISH_BAD_NAME` | macro / define | [include/flashvm/avm1_rtmp.h:41](../include/flashvm/avm1_rtmp.h#L41) |
| `FVM_AVM1_RTMP_PUBLISH_FAILED` | macro / define | [include/flashvm/avm1_rtmp.h:40](../include/flashvm/avm1_rtmp.h#L40) |
| `FVM_AVM1_RTMP_PUBLISH_STARTED` | macro / define | [include/flashvm/avm1_rtmp.h:39](../include/flashvm/avm1_rtmp.h#L39) |
| `FVM_AVM1_RTMP_SHARED` | macro / define | [include/flashvm/avm1_rtmp.h:42](../include/flashvm/avm1_rtmp.h#L42) |
| `FVM_AVM1_RTMP_SHARED_FLEX` | macro / define | [include/flashvm/avm1_rtmp.h:43](../include/flashvm/avm1_rtmp.h#L43) |
| `FVM_AVM1_RTMP_SUBSCRIBED` | macro / define | [include/flashvm/avm1_rtmp.h:37](../include/flashvm/avm1_rtmp.h#L37) |
| `FVM_AVM1_RTMP_UNSUBSCRIBED` | macro / define | [include/flashvm/avm1_rtmp.h:38](../include/flashvm/avm1_rtmp.h#L38) |
| `fvm_avm1_rtmp_update` | function | [include/flashvm/avm1_rtmp.h:84](../include/flashvm/avm1_rtmp.h#L84) |
| `FVM_Context` | struct | [src/core/runtime.hpp:371](../src/core/runtime.hpp#L371) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
