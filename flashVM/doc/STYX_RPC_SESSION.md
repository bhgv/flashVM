# fvm_styxrpc_session_bind

[Русский](STYX_RPC_SESSION.ru.md) · [Header](../include/flashvm/styxrpc_session.h) · [Source](../src/styxrpc/session.c) · [Close](STYX_RPC_SESSION_CLOSE.md)

Link `flashvm_styxrpc` and include `flashvm/styxrpc_session.h`.

```c
FVM_Result fvm_styxrpc_session_bind(FVM_Context *context, FVM_StyxRpcSession *binding,
    struct StyxClient *client, const StyxRpcProgram *program, FVM_Value *object);
```

On the context owner thread, supply a zero-initialized binding in stable host
storage and an already mounted session. File I/O and ordinary module calls
accept a null program. For scoped calls, supply a program descriptor with a
nonzero PID in the session's reverse tree. Its optional parent PID and descriptor
mask are copied. The host publishes `.var`, `.fd` and `.vfs` before
serving the connection. Those callbacks can use host-owned data on a
separate dispatcher thread. FlashVM objects stay on their own owner thread.

On success `object` receives a new AS object. Root or store that value before allocating other VM objects. The
binding is one-shot and borrows its client. Invalid input returns
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). Other errors follow the FlashVM object allocation
and registration APIs. On failure the output is preserved.

| AS call | Result and contract |
| --- | --- |
| [`status()`](STYX_RPC_STATUS.md) | Current state of the attached session. |
| `stat(path)` | `[status, lengthHigh, lengthLow, mode, directory]`. Length consists of two unsigned 32-bit words. Hidden service paths report status 1. Metadata fields are zero/false on failure. |
| `read(path, offset, count)` | `[status, bytes]`. Returns a dense Array containing the confirmed prefix, up to 2048 bytes. EOF is a successful short result. |
| `write(path, offset, bytes)` | `[status, confirmedCount]`. Accepts at most 2048 own indexed byte values in 0–255. Property reads can invoke getters before sending. A successful result can describe a short prefix. |
| [`call(module, name, args)`](STYX_RPC_CALL.md) | Result of the named function, with types from its published interface. |
| [`loadModule(path, ...methods)`](STYX_RPC_LOAD_MODULE.md) | Check and load named methods. |
| [`intVariable(path, writable)`](STYX_RPC_INT_VARIABLE.md) | Open a live Int32 proxy. |
| [`newNode(path, permissions, callback)`](STYX_RPC_NEWNODE.md) | Publish a callback file on the paired player. |
| [`exec(path[, bytes])`](STYX_VFS_EXEC.md) | Call an executable node and return its byte reply. |
| [`openMessages(root, ...types)`](STYX_RPC_OPEN_MESSAGES.md) | Open a named UniBus port. |

The host sets the caller PID, parent and inherited FD policy.

File paths use the [working directory](STYX_VFS_CD.md) or an absolute path
within the attachment. AS offsets are exact integers from 0 to 2⁵³−1. For file operations,
status 0 means confirmed transfer, 1 means no operation on a file was
admitted, 2 means confirmed failure and 3 means uncertainty. Confirmed
bytes remain meaningful on partial failure. VM allocation failure after
a file operation does not authorize a replay. Module calls and file
operations are synchronous native calls using the session's I/O deadlines.
Use a dedicated owner thread that can wait.

Keep the binding alive while methods can be called. Close it before releasing
the session. See the [module caller](../tests/styxrpc/peer-caller.as) and
[VFS test](../tests/styxrpc/vfs.c).

For ordinary paths and long-lived file handles, see the [vfs and os file methods](STYX_RPC_OS.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:352](../src/core/runtime.hpp#L352) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_styxrpc_session_bind` | function | [include/flashvm/styxrpc_session.h:30](../include/flashvm/styxrpc_session.h#L30) |
| `FVM_StyxRpcSession` | struct | [include/flashvm/styxrpc_session.h:18](../include/flashvm/styxrpc_session.h#L18) |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
<!-- source-links:end -->
