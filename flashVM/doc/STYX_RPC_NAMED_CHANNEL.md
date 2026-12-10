# vfs.chan(path [, slots [, mode]])

[Русский](STYX_RPC_NAMED_CHANNEL.ru.md) · [Default session](STYX_RPC_DEFAULT.md) · [FlashVM implementation](../src/styxrpc/session_named_channel.cpp) · [Wire protocol and Limbo](../../lib/styxrpc/reference/named_channel.md)

Named channels use the [unified S-record format](UNIBUS_SRECORD.md#opening-a-port) with nested records.
For AS3 in SWF 9, use [`flashvm.Channel.open`](AS3_CHANNEL_OPEN.md).

`vfs.chan(path [, slots [, mode]])` opens a named channel on the paired session. `os.chan(path [, slots [, mode]])`
uses the same session. An absolute path starts at the session root. A relative path starts at
[`pwd()`](STYX_VFS_PWD.md). Each call owns one participant. If the name is free, the
current namespace receives a channel binding. In DisVM its parent must permit writing
and traversal. An existing ordinary file, directory, or reserved name causes
an error. An existing channel admits another participant at its
original capacity.

`slots` is an optional integer Number from 0 to 8. Zero, the default,
selects a rendezvous. A positive number is the number of complete
messages that the port queues in first-in, first-out order. Each
participant opens the same path with the same capacity. A different
capacity, a non-integral value or an unavailable service refuses the open.

Optional `mode` controls the default recv result. `"mixed"` returns the
decoded value, `"srecord"` returns the complete record, and `"bytes"`
returns its body. [Flags for an individual call](STYX_RPC_NAMED_RECV.md)

[Two FlashVMs](STYX_RPC_PEER_CHANNELS.md) share the named namespace of the
forward player, including its name reservations and cell leases.

| Method | Effect |
| --- | --- |
| [`recv([flags])`](STYX_RPC_NAMED_RECV.md) | Takes the oldest queued message or waits for a writer. |
| [`send(val [, flags])`](STYX_RPC_NAMED_SEND.md) | Waits for a free buffer slot or a matching reader. |
| [`delete()`](STYX_RPC_NAMED_DELETE.md) | Releases this participant. |

The last release discards unread messages, releases their cell leases and removes the exact VFS binding. GC of an unreachable object
queues the same release, and ending the attachment retires its fids.
An extracted method retains its channel object. The ordinary FlashVM file
API hides the service and refuses access to a channel name.

```actionscript
var work = vfs.chan("/jobs");
var job = work.recv();
var sent = work.send(job);
var released = work.delete();
```

To enqueue without waiting for a reader, both sides open with the same
positive capacity. Keep at least one participant enrolled until the
messages are drained. In this example a separate participant has
already opened `/jobs` with two slots.

```actionscript
var work = vfs.chan("/jobs", 2);
work.send(ref 2);             // The first free slot now owns a lease on this literal cell.
work.send("ready");           // The next slot holds a copied String.
work.delete();                // The other participant can still drain both frames.
```

Run the corresponding producer or consumer on another execution thread or in
the peer VM. In the stock paired player, a call on the movie owner suspends
frame advancement until it returns. DisVM can continue while the movie waits.
The player acknowledges `.state start` before executing the first frame.

Inside a paired [asinc task](ASINC_VFS.md), these calls wait on the worker.
[`cancel()`](ASINC_CANCEL.md) flushes a pending data exchange by tag and
closes the task's enrollment. A submitted send can already be in the
buffer or with a reader when cancellation arrives. An unmatched send
waiting for space is removed by closing its fid.


A task can also cancel attachment or access to a shared cell received
through a named channel. Cell access uses its own temporary fid and
retains the original lease.
[Detached task VFS](ASINC_VFS.md) · [SDK cell guide](../../lib/styxrpc/reference/named_cell.md).
