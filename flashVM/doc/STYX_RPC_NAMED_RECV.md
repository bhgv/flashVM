# Named channel recv([flags])

[Русский](STYX_RPC_NAMED_RECV.ru.md) · [vfs.chan](STYX_RPC_NAMED_CHANNEL.md) · [Implementation](../src/styxrpc/session_named_channel.cpp)

Take the oldest queued message or wait for the oldest pending writer.

A structured message preserves the copied graph’s aliases and rebinds its declared live own slots. Read a member normally and assign to it to write through its lease. [Structured message example](../../lib/styxrpc/tests/flashvm/NAMED_FIELDS.md).

## Syntax

Call `port.recv(channel.SRECORD)` for the complete record. `port.recv(channel.SRECORD_DATA)` gives the body with the original tag and CRC metadata. The two view flags are mutually exclusive and retain the named port’s blocking behavior.

```actionscript
port.recv([flags])
```

When a returned view describes named cells, it shares a separate
lease with its body and children. The view can be sent again after the
next receive or the port's deletion. Collection of the last related view
schedules that lease for release.

## Availability

Available in the StyxRPC-enabled player and paired detached tasks when
the session provides named channels. `port` is the object returned by
[`vfs.chan(path [, slots])`](STYX_RPC_NAMED_CHANNEL.md). Omit `flags` or use `0` for the port's default.

## Return value and errors

A regular message returns a decoded value. A live cell descriptor
issued by this session attaches a new lease and returns a transparent
reference. Reading a bound name accesses the cell. Assigning to the name replaces its local binding. A write through a field bound to the reference accesses the shared cell.
Its lease can remain live after the channel participant closes.

A whole shared Array, Object or hybrid table supports [live member access](STYX_RPC_NAMED_MEMBERS.md).

A mixed vector decodes to an [Array with live slots](STYX_RPC_NAMED_VECTOR.md).

A closed channel, malformed frame, failed attachment or broken connection
raises an exception. A movie-owner call can wait between frames. In an
[asinc task](ASINC_TASK.md), [`cancel()`](ASINC_CANCEL.md) can also stop
attachment to the incoming cell. The read may already have consumed a frame before cancellation.

A remote module Int32 reference opens the original export on its first read
or assignment. These operations support cancellation in an `asinc` task.
References to local exports use the movie context.
[Runnable FlashVM and DisVM example](../../lib/styxrpc/examples/disvm/INT32_REFERENCES.md).

[Native Limbo Int32 fields](../../disVM/runtime/STYX-NATIVE-FIELDS.md) also use module references.

## Example

The sender publishes a numeric cell with
[`send(ref counter)`](STYX_RPC_NAMED_SEND.md). The receiver reads and
updates that numeric value. Run the sender on another execution thread
or in the peer VM.

```actionscript
var port = vfs.chan("/jobs");
var state = [];
state.counter = port.recv();
var previous = state.counter + 0; // Read the shared value here.
state.counter = previous + 1;   // Assign through the received reference.
var released = port.delete(); // Release this channel participant.
```

Both leases see the increment after assignment is acknowledged. Writers
that need an atomic read/modify/write sequence must coordinate it at
the application level.

[Shared cell contract](../../lib/styxrpc/reference/named_cell.md) ·
[Complete C and Limbo example](../../lib/styxrpc/examples/shared-cell/README.md)
