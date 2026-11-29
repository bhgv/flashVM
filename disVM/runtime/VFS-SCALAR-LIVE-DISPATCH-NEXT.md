# Vfsnative.scalarlivedispatchnext

[Русский](VFS-SCALAR-LIVE-DISPATCH-NEXT.ru.md) · [Declaration](../module/vfsnative.m) · [Implementation](vfs/scalar_live_owner.inc)

```limbo
scalarlivedispatchnext: fn(path: string, tag: big): (int, big);
```

Load `Vfsnative` at `Vfsnative->PATH`. The hosted resident dispatcher uses
this entry point to take one scalar request from its native inbox and
prepare its private reply and cancellation scope for a worker.

| Parameter | Accepted value |
| --- | --- |
| `path` | Owner's request file mounted by the live loader. |
| `tag` | `big 72` for `int → int` or `big 76` for `big → big`. |

The call blocks until a request arrives or the inbox closes. Result
`(2, value)` reserves the current request for worker handoff. Pass it to
the dispatcher in the [resident loop](../limbo/scalarowner_loaded.b).
Result `(0, 0)` means the inbox has closed. Result `(-1, 0)` means the
request's scope was rejected. An invalid tag, file or decode raises a
Limbo exception. A caller already holding an invocation scope also
gets an exception.

The inbox and its provider belong to the resident service. One
dispatcher drains each inbox. The worker calls `scalarcallstart()`
before executing the linked export and uses
[`scalarlivereply`](VFS-SCALAR-LIVE-REPLY.md) to deliver the result.

[Waiting worker](VFS-SCALAR-CALL-WAITING.md) · [Paired examples](../../lib/styxrpc/tests/flashvm/REENTER.md)
