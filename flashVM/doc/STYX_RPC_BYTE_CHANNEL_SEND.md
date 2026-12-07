# Reference channel send

[Русский](STYX_RPC_BYTE_CHANNEL_SEND.ru.md) · [Paired byte channel](STYX_RPC_BYTE_CHANNEL.md) · [Implementation](../src/styxrpc/module_ref_carrier.cpp)

```actionscript
port.send(value [, flags])
```

Encode `value` and send one frame through the carrier. Ordinary values and objects are copied, retaining supported object aliases and cycles. Explicit `ref` selects an existing publication of type `int`, `big` or `string` at the root or in an object or Array member. The descriptor retains its original pair, Qid, access mode and kind.

A complete `SRecord` keeps its original bytes, and an `SRecordData` body gets one header. An explicit `ref` to an ordinary slot uses a named-cell lease. A rejected probe retires its unsent ticket.

| Flags | Behavior |
| --- | --- |
| 0 or omitted | Use the underlying channel's ordinary send. |
| `Channel.NOWAIT` | Probe. False means the frame was left unsent. |
| `Channel.COPY` | Snapshot an ordinary argument, including the current contents of live members. |
| `Channel.NOWAIT + Channel.COPY` | Probe with a snapshot. |
| `Channel.SRECORD` | Accept a complete record or an Array containing its wire bytes. |
| `Channel.SRECORD_DATA` | Accept a record body or an Array containing its bytes. |

Returns the carrier's Boolean. An explicit root `ref` with `COPY`, a missing publication, invalid flags, a closed channel, or a frame exceeding 8192 bytes raises an error. Serialize calls on the handle. A copied graph is captured before the carrier attempts the send.

```actionscript
var sent = port.send(["counter", ref state.total], Channel.NOWAIT);
```

[recv](STYX_RPC_BYTE_CHANNEL_RECV.md) · [Limbo decoder](../../disVM/runtime/styx-named-api/unpack.md) · [Running pair](../../lib/styxrpc/tests/flashvm/AGGREGATE.md)
