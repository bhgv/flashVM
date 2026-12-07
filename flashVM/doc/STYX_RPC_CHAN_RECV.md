# vfs.recv

[Русский](STYX_RPC_CHAN_RECV.ru.md) · [Send](STYX_RPC_CHAN_SEND.md) · [Implementation](../src/styxrpc/session_channel.c) · [Default session](STYX_RPC_DEFAULT.md)

`vfs.recv([flags])` consumes the next buffered message in arrival order. Without a flag it returns the ActionScript value. The negotiated schema also returns copied graphs, `SRecordData` for tag 12 and a complete `SRecord` for an unknown tag.

`Channel.SRECORD` returns the complete record with its tag and CRC. `Channel.SRECORD_DATA` returns its body with the original metadata. In the unified profile these views see the original bytes. For a legacy scalar message the queue constructs a canonical record. The two view flags are mutually exclusive. `Channel.NOWAIT` may be added to either.

The movie owner reads the local queue without wire I/O. An empty queue returns `undefined`. A queued `undefined` has the same result without a flag. Use `vfs.ready()` to check for a message before reading.

The default application mailbox exchanges copied values. Use a record view flag to inspect an Int32 descriptor.
