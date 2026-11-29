# Vfsnative.scalarcallwaiting

[Русский](VFS-SCALAR-CALL-WAITING.ru.md) · [Declaration](../module/vfsnative.m) · [Implementation](vfs/dynamic_owner.c)

```limbo
scalarcallwaiting: fn(worker: int): int;
```

The hosted live-module dispatcher calls this function with the positive PID of its retained primary worker and an armed incoming scoped call. It returns 1 while that worker has registered a native VFS descriptor wait, or 0 when the PID has retired, the wait ended, or the arguments or caller state are invalid. This is an instantaneous observation and grants no access to the worker. It borrows no managed pointers and does no file I/O.

The live-module dispatcher first checks the primary worker’s completion. If the worker is blocked in a descriptor operation, the dispatcher can use a bounded extra worker for that invocation. Each such invocation owns a separate reply and cancellation scope. [Paired example](../../lib/styxrpc/tests/flashvm/REENTER.md)

[Live scalar dispatcher](VFS-SCALAR-LIVE-DISPATCH-NEXT.md)
