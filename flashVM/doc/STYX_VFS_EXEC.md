# vfs.exec

[Русский](STYX_VFS_EXEC.ru.md) · [Session](STYX_RPC_DEFAULT.md) · [AS implementation](../src/styxrpc/session_exec.c#L16) · [C SDK](../../lib/styxrpc/reference/node_exec.md)

```actionscript
reply = vfs.exec(path[, bytes[, capacity]])
```

Call a peer callback published as an executable node through
[`vfs.newNode`](STYX_RPC_NEWNODE.md) or the C SDK. In the paired player
`os.exec` invokes the same method on the same object. The invocation
uses the attached libstyxrpc session.

| Argument | Meaning |
| --- | --- |
| `path` | VFS path up to 1024 bytes after normalization, excluding the leading slash. Absolute paths start at the peer root. Relative paths start at the session's [working directory](STYX_VFS_PWD.md). The root itself and reserved components are invalid. |
| `bytes` | Optional dense array of exact numbers from 0 through 255, or a string copied as UTF-8. The limit is 65,536 bytes. Omission, an empty array, or an empty string sends zero bytes. |
| `capacity` | Optional integer from the input length through 65,536. The native adapter pads the request to this extent with zero bytes and reserves the same extent for the reply. By default the input byte count sets the capacity. |

The result is a new dense Array with the confirmed reply. Its length fits
in the reserved extent and may be zero. The method snapshots the input
before sending and leaves it untouched. Reading the length and indexed
properties can run getters before submission.

Invalid arguments fail before any remote request. Service admission,
provider refusal and transport errors raise exceptions. A failed reply
can follow an execution. The SDK never replays a call automatically.
The method blocks the movie's owner thread. A peer callback should reply
before making a synchronous call back into the waiting movie.

[Mounted AS2 workers](ASINC_VFS.md) can call the same method. It waits on
the worker thread, resolves relative paths against the worker's directory
and uses a private fid for each invocation. Task cancellation can flush
outstanding exchange requests. The peer may have already run a callback.

Nodes can be published by FlashVM, a hosted SDK server and stock DisVM.
[Publication from Limbo](../../disVM/runtime/STYX-EXEC-PUBLISH.md) uses
the same bidirectional session.

```actionscript
os.cd("/tools");
var args = [255, 40, 0, 23];
var result = vfs.exec("apply", args);
```

The [paired AS handler](../../lib/styxrpc/tests/flashvm/execute_apply.as)
returns the invocation count and both endpoints of the input. The
[test caller](../tests/styxrpc/peer-exec-caller.as) exercises both method
spellings. Add `--exec-only` to the [two-player check](STYX_RPC_PLAYER.md)
to run this scenario by itself.
