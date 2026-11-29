# Named channel delete()

[Русский](STYX_RPC_NAMED_DELETE.ru.md) · [vfs.chan](STYX_RPC_NAMED_CHANNEL.md) · [Code](../src/styxrpc/session_named_channel.cpp)

`port.delete()` releases the object's participation and returns
`undefined`. It accepts no arguments and can be called again safely. The
channel and unread queued messages remain available until its last participant retires. That close discards the remaining messages and drops their cell leases. Each later
`vfs.chan(path [, slots])` creates a fresh channel if the path has become free.
