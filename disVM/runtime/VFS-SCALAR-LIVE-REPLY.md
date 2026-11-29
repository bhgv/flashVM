# Vfsnative.scalarlivereply

[Русский](VFS-SCALAR-LIVE-REPLY.ru.md) · [Declaration](../module/vfsnative.m) · [Implementation](vfs/scalar_live_owner.inc)

```limbo
scalarlivereply: fn(success: int, value: big);
```

Load `Vfsnative` at `Vfsnative->PATH`. From the current live scalar worker,
send one signed result on the private reply. The native function
consumes that invocation's scope and returns no Limbo value.

| Parameter | Accepted value |
| --- | --- |
| `success` | `1` for a scalar result. Any other value selects an error reply. |
| `value` | Signed result or scalar error code. Widen an `int` result to `big` before passing it. |

Call this once for each started scalar invocation. The function may
perform native mailbox I/O. A missing live scalar scope or a failed
reply write raises a Limbo exception. The reply uses scalar tag 73 and
the original call fid. A flush or clunk can make a reply undeliverable.

The [typed worker](../limbo/scalarowner_pool.b) calls this after the
linked export returns or its exception handler runs. It samples
`callcancelled()` before releasing the scope so the pool can retire
the executing worker on cancellation.

[Dispatch](VFS-SCALAR-LIVE-DISPATCH-NEXT.md) · [C SDK call status](../../lib/styxrpc/reference/scalar_invoke.md)
