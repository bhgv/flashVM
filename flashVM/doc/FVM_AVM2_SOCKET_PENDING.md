# fvm_avm2_socket_pending

[Русский](FVM_AVM2_SOCKET_PENDING.ru.md) · [Overview](AVM2_OUTPUT_PROGRESS.md) ·
[Source tutorial](../examples/actionscript/swf13_output_progress/README.md)

Read the count of bytes pending in an initialized native AS3 Socket without
consuming its output. Include [flashvm/avm2_socket.h](../include/flashvm/avm2_socket.h)
and link FlashVM. The declaration is C89-compatible.

```c
FVM_Result fvm_avm2_socket_pending(FVM_Context *context, FVM_Object *socket, size_t *out);
```

| Argument | Meaning |
| --- | --- |
| context | Borrowed owning VM context. |
| socket | Borrowed, live and rooted initialized Socket of this context. |
| out | Writable size_t receiving bytes, not bits, packets or milliseconds. |

Returns [`FVM_OK`](../include/flashvm/flashvm.h#L44) and writes the staged plus queued unsent count, or zero
when disconnected. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) for null pointers, another
context's object, a non-Socket, or during GC or teardown. [`FVM_ERROR`](../include/flashvm/flashvm.h#L45) if
the sum cannot be represented in size_t. Failure leaves out unchanged.
Only on the context owner: no network I/O or allocation, no callback,
only a short queue mutex. Do not retain the pointer beyond its existing
root/pin lifetime. The worker may write more bytes immediately after return.
A caller can use the value for backpressure decisions; delivery to a
remote application is not implied. The host call is profile-independent.

```c
size_t bytes;
FVM_Result status = fvm_avm2_socket_pending(context, socket, &bytes);
if (status == FVM_OK && bytes == 0)
{
    /* The current native output queue is drained; no remote ACK implied. */
}
```

See [implementation](../src/avm2/socket.cpp), [job queue](../src/standard/connection/xml_socket_job.cpp)
and the [Socket guide](AVM2_SOCKET.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm2_socket_pending` | function | [include/flashvm/avm2_socket.h:27](../include/flashvm/avm2_socket.h#L27) |
| `FVM_Context` | struct | [src/core/runtime.hpp:379](../src/core/runtime.hpp#L379) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Object` | struct | [src/core/runtime.hpp:232](../src/core/runtime.hpp#L232) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
