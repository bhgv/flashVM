# vfs.send

[Русский](STYX_RPC_CHAN_SEND.ru.md) · [Receive](STYX_RPC_CHAN_RECV.md) · [Implementation](../src/styxrpc/session_channel.c) · [Default session](STYX_RPC_DEFAULT.md)

`vfs.send(value [, flags])` queues one message on the player’s default exchange. It returns `true` after the SDK copies the message or `false` when the peer port is closed or the queue is full. Call it on the movie owner thread. It performs no synchronous wire I/O.

Strings, scalars and `null` are sent as values. A negotiated `styxrpc.srecord` schema also accepts copied Object and Array values, `SRecordData` bodies and complete `SRecord` values. The complete record limit is 16,384 bytes. A body gets one envelope. A complete record keeps every byte.

Supply `Channel.SRECORD` for a complete record or a dense Array of its bytes. `Channel.SRECORD_DATA` accepts a body or a dense byte Array. A body view retains its original tag. A new byte Array uses tag 12. Passing both view flags raises an argument error. `Channel.NOWAIT` and `Channel.COPY` can combine with one view flag. The queue always copies the message and checks capacity immediately.

```actionscript
var ok = vfs.send([0, 255], Channel.SRECORD_DATA);
```
