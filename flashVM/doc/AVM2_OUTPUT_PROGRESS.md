# Socket output progress (FP11.0 / SWF 13)

[Русский](AVM2_OUTPUT_PROGRESS.ru.md) · [Socket transport](AVM2_SOCKET.md) ·
[API profiles](AVM2_API_PROFILE.md) · [Runnable AS3 tutorial](../examples/actionscript/swf13_output_progress/README.md)

A document that streams binary messages should be able to distinguish staging
bytes in the VM, transferring them to the native TCP worker, and the worker
actually handing them to the operating system. None of these operations
confirms that the remote application processed the message.

## ActionScript interface

| Member | Contract |
| --- | --- |
| `Socket.bytesPending:uint` | Read-only count, staged bytes plus unsent bytes in the active TCP attempt; zero when disconnected; values above uint max saturate in AS3, while the C API retains size_t. |
| `OutputProgressEvent.OUTPUT_PROGRESS:String` | Event type `outputProgress`. |
| `OutputProgressEvent(type:String, bubbles:Boolean=false, cancelable:Boolean=false, bytesPending:Number=0, bytesTotal:Number=0)` | An explicit event, independent of any socket. Both counters are writable Number, including fractional and greater-than-32-bit values. |
| `bytesPending:Number` | In a transport-generated event, unsent bytes of the flushed queue at the time of its snapshot. |
| `bytesTotal:Number` | Total bytes accepted into that connection's flushed queue since it began, including previously sent bytes. |
| `clone():Event` | Independent event preserving type and payload. |
| `toString():String` | Event fields and the two counters. |

See the shared [payload event implementation](../src/avm2/payload_events.cpp)
and [owner-side Socket binding](../src/avm2/socket.cpp).
The native property checks the calling movie's profile; a native socket
enables transport events according to its declaring movie's profile.
An explicit older profile or a SWF 12 container does not expose the new
class even when the host can execute SWF 13. Static references fail admission;
string definition probes find no such class. The same gate handles `in`,
`hasOwnProperty` and non-enumerability. Writing the admitted native property
raises ReferenceError #1074; writing the missing property raises #1056.

## Delivery and lifetime

1. Write methods stage bytes using the existing AMF/ByteArray codec.
2. Successful `flush()` queues a bounded copy, increments the per-attempt
   counter, and clears staging. A rejected queue does not increment the count.
3. The worker subtracts only bytes accepted by the native write call.
4. The owner polls the coalesced latest snapshot before retiring an established
   connection. The worker never calls ActionScript or holds VM objects.
5. The callback may close or reconnect. The retired attempt publishes no
   later callbacks. A fresh attempt starts with zero counts.

The same owner operation is used by interpreter and JIT. The host can read
the state using [fvm_avm2_socket_pending](FVM_AVM2_SOCKET_PENDING.md),
independently of historical guest profile. The existing network policy
and host/Dis ownership model are unchanged. The event is nonbubbling and
noncancelable when delivered from the transport.

## Limitations

This is bounded TCP worker progress, not remote acknowledgement or a hard
real-time delivery promise. Polling may coalesce multiple partial writes;
an event count is not a packet count. Different event delivery timing,
SSL/TLS-specific progress, application-level acknowledgements, large
backpressure tests and full FP11.0 catalogue remain separate work.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm2_socket_pending` | function | [include/flashvm/avm2_socket.h:27](../include/flashvm/avm2_socket.h#L27) |
<!-- source-links:end -->
