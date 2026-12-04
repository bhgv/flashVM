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
nonzero ticket from the request. `play` is zero for a session event and the
matching receive ticket for a stream event.

| `event` | Scope | Meaning |
| --- | --- | --- |
| [`FVM_AVM1_RTMP_OPENED`](../include/flashvm/avm1_rtmp.h#L19) | Session | The server accepted the application. |
| [`FVM_AVM1_RTMP_CONNECT_FAILED`](../include/flashvm/avm1_rtmp.h#L20) | Session | The application failed to open. |
| [`FVM_AVM1_RTMP_CLOSED`](../include/flashvm/avm1_rtmp.h#L21) | Session | The transport lost the open connection. |
| [`FVM_AVM1_RTMP_DATA`](../include/flashvm/avm1_rtmp.h#L22) | Play | The next contiguous portion of a single FLV byte stream, starting with its header. |
| [`FVM_AVM1_RTMP_EOF`](../include/flashvm/avm1_rtmp.h#L23) | Play | The server ended the play and the application connection can receive a new play. |
| [`FVM_AVM1_RTMP_PLAY_FAILED`](../include/flashvm/avm1_rtmp.h#L24) | Play | The play failed while the transport retained the application. |

For [`FVM_AVM1_RTMP_DATA`](../include/flashvm/avm1_rtmp.h#L22), pass non-null `bytes` and a positive `size` in
bytes. For other events pass null and zero. Deliver session open before
media, data in wire order and one terminal event for each completed play.
FlashVM enforces the FLV input and decoder budgets and borrows no storage on
return. Closing the grant or context invalidates pending tickets.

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
| `FVM_AVM1_RTMP_CLOSED` | macro / define | [include/flashvm/avm1_rtmp.h:21](../include/flashvm/avm1_rtmp.h#L21) |
| `FVM_AVM1_RTMP_CONNECT_FAILED` | macro / define | [include/flashvm/avm1_rtmp.h:20](../include/flashvm/avm1_rtmp.h#L20) |
| `FVM_AVM1_RTMP_DATA` | macro / define | [include/flashvm/avm1_rtmp.h:22](../include/flashvm/avm1_rtmp.h#L22) |
| `FVM_AVM1_RTMP_EOF` | macro / define | [include/flashvm/avm1_rtmp.h:23](../include/flashvm/avm1_rtmp.h#L23) |
| `FVM_AVM1_RTMP_OPENED` | macro / define | [include/flashvm/avm1_rtmp.h:19](../include/flashvm/avm1_rtmp.h#L19) |
| `FVM_AVM1_RTMP_PLAY_FAILED` | macro / define | [include/flashvm/avm1_rtmp.h:24](../include/flashvm/avm1_rtmp.h#L24) |
| `fvm_avm1_rtmp_update` | function | [include/flashvm/avm1_rtmp.h:59](../include/flashvm/avm1_rtmp.h#L59) |
| `FVM_Context` | struct | [src/core/runtime.hpp:352](../src/core/runtime.hpp#L352) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
