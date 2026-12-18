# flashvm.Channel.open(path [, capacity [, mode]])

[Русский](AS3_CHANNEL_OPEN.ru.md) · [Named channel contract](STYX_RPC_NAMED_CHANNEL.md) ·
[Implementation](../src/styxrpc/session_named_channel.cpp)

Open a named channel in the mounted StyxRPC session from AVM2. Import
`flashvm.Channel` in the SWF 9 script. The channel can be shared with a
Limbo program that opens the same name through `Styxnamed`.

| Argument | Meaning |
| --- | --- |
| `path` | Absolute channel name in the session or a path relative to the session's current directory. A free name creates a channel under the namespace's usual permissions. |
| `capacity` | Integer from 0 to 8. The default 0 waits for a matching sender and receiver. A positive value counts queued messages. Every participant requests the same capacity. |
| `mode` | Default receive view. `"mixed"` decodes the value, `"srecord"` returns the complete record, and `"bytes"` returns the body. The default is `"mixed"`. |

The call returns a `Channel` handle for one participant. An invalid argument,
missing session, insufficient permissions or conflicting capacity fails the
call. `send` and `recv` can wait for the other participant. Run that
participant in another task or VM. A worker's cancellation interrupts a
pending named channel call. Use `close()` to release the handle. Each
received live reference retains its own lease. See the [send](STYX_RPC_NAMED_SEND.md)
and [recv](STYX_RPC_NAMED_RECV.md) contracts for StyxRPC value and flag rules.

A detached task can open the same named channel on its inherited VFS route.
The worker owns its handle and can release it through `close()`.

```actionscript
import flashvm.Channel;
import flashvm.Ref;

var channel:Channel = Channel.open("/avm2-cells");
var counter:Ref = new Ref(4);
channel.send(counter);
channel.close();
```

In this excerpt another participant already opened `/avm2-cells` with
capacity zero and is ready to receive. The paired test checks live writes,
revision conflicts and a lease that survives closing the channel.
[Live references](AS_VARIABLE_REFS.md#as3-in-swf-9) ·
[FlashVM and DisVM test](../../lib/styxrpc/tests/flashvm/avm2_cells.py)
