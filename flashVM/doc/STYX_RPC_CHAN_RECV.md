# vfs.recv

[Русский](STYX_RPC_CHAN_RECV.ru.md) · [Send](STYX_RPC_CHAN_SEND.md) · [Implementation](../src/styxrpc/session_channel.c) · [Default session](STYX_RPC_DEFAULT.md)

`vfs.recv()` takes no arguments and returns the next buffered AS Number,
Boolean, counted string or `null` in arrival order. An empty queue returns
`undefined`. The movie owner reads its local mailbox and does no wire I/O.
An unsupported or invalid record is consumed and raises an argument error.

The negotiated profile also returns copied graphs, `SRecordData` for tag 12 and `SRecord` for frames available for inspection. A queued `undefined` gives the same return value as an empty queue. Use `vfs.ready()` before reading to check for a queued value.
