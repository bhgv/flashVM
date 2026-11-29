# Reenter a live Dis export from a reverse file callback

[Русский](REENTER.ru.md) · [Live Dis loading](../../../../flashVM/doc/STYX_RPC_LIVE_DIS.md) · [C SDK owner step](../../reference/server_owner_step_for.md)

A live Dis export can read or write a file on the calling peer while its
Styx invocation is still open. The peer can use that file callback to call
the same export on the same loaded instance. Use a different input for
the nested call so it takes the branch that returns immediately.

## FlashVM and Limbo example

1. The [Limbo runner](reenter_pair.b) starts the SWF on the paired session.
   The [ActionScript entry point](reenter_pair.as) loads the Dis image,
   closes the source handle and publishes two callback files.
2. The [Limbo declarations and implementation](reenter_library.b) define
   `ask: fn(value: int): int`, `magnitude: fn(value: big): big` and
   `caption: fn(value: string): string`. The outer `ask(5)` reads two bytes
   from `/peer/roundtrip/answer` and writes one byte to `/peer/roundtrip/report`.
3. The [ActionScript callbacks](reenter_callback.as) call `ask(41)` while
   `ask(5)` waits, and `ask(33)` from the write callback. The read returns
   byte 42 and the length of `"inner:probe"`, which is 11. The report write
   confirms 34 on the same export. The outer result is `5 + 100*42 + 11 = 4216`.
4. The entry point repeats the read through `caption("outer")`, returning
   `"round:4216"`, and through `magnitude("-9223372036854775808")`,
   returning the exact decimal String `"-9223372036854771597"`. The
   callback also invokes `magnitude("9223372036854775806")` and checks
   `"9223372036854775807"` before completing the read.
5. The SWF calls `ask(100)` to check reuse, removes its two VFS nodes and
   unloads the proxy. The runner prints `PASS native reenter RPC paired VMs`
   after observing the completion marker.

## Standalone C SDK example

The [C peer](reenter_sdk.c) publishes the same two callback files from a
native dispatcher thread. Its main thread loads the image with
[`styxrpc_module_live_open`](../../reference/module_live_open.md) and holds
the directory and its request lease. Both threads use
[`styxrpc_scalar_invoke_at`](../../reference/scalar_invoke_at.md) with the
compiled signature and the same directory. The peer checks an application
error from `ask(-1)`, an unchanged C result on error, then stops `ask(-2)` after its deferred
reverse read starts. It checks that DisVM flushes that read and can still
answer `ask(100)`. The C peer closes both fids. The [DisVM runner](reenter_sdk.b)
reads the success marker after that cleanup.

Run the paired tests with a hosted StyxRPC build configured for DisVM and
the FlashVM player. CTest exercises the interpreter and JIT with Unix
stream sockets and TCP.

```sh
ctest --test-dir <build> -R 'styxrpc-(native-reenter|disvm-reenter-sdk)' --output-on-failure
```

## Dispatch and lifetime

Every invocation owns its response fid and native reply mailbox. If the
primary Dis worker has finished, the dispatcher reuses it. When that worker
is waiting in native VFS descriptor I/O, the dispatcher can assign the
incoming call to one of up to eight extra workers per live module. Keep
callback files and the module lease alive through the outer reply, and
serialize operations on each open callback fid. A call can fail if the
worker budget is exhausted or a callback ends without the requested bytes.

The direct `int` and `big` calls use the original scalar wire tags and the
existing reverse mount. The owner installs a private reply and a token for
the call fid. Closing that fid cancels the corresponding runnable scope.
An already submitted operation may have produced effects.

[Styx server setup](../../../../disVM/native/terminal/UNIBUS-SERVER-SCOPED-SET.md) · [Owner dispatch](../../../../disVM/runtime/VFS-SCALAR-LIVE-DISPATCH-NEXT.md)
