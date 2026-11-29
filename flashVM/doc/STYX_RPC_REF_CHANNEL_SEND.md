# Reference channel send

[Русский](STYX_RPC_REF_CHANNEL_SEND.ru.md)

[vfs.refChannel](STYX_RPC_REF_CHANNEL.md) · [Implementation](../src/styxrpc/module_ref_carrier.cpp)

```actionscript
refs.send(ref value [, flags])
```

Send a published export reference already available on this pair.
`value` selects a member or binding holding that reference. The `ref`
operand preserves its exact role, Qid, mode and kind. The scalar content
is left in its original VM. Supported kinds are `int`, `big` and `string`.
An ordinary local binding would require publication first.

Omit `flags` or pass 0 for the carrier's default. `channel.NOWAIT` asks
the carrier for a probe. The return value is the carrier's Boolean
result. A failed probe leaves the frame unsent. An unavailable scope,
closed channel or unsupported operand raises an error. Keep the export
published while the reader may use it. Serialize operations on a channel
handle. The carrier controls blocking, delivery and cancellation.

```actionscript
var sent = refs.send(ref state.total, channel.NOWAIT);
```

Use the opposite [recv](STYX_RPC_REF_CHANNEL_RECV.md) or a Limbo
`<-carrier` followed by [Styxmodref.adopt](../../disVM/runtime/styx-modref-api/adopt.md).
[Running pair](../../lib/styxrpc/tests/flashvm/NAMED_FIELDS.md)
