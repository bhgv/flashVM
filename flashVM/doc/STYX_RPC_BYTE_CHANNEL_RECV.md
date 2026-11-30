# Reference channel recv

[Русский](STYX_RPC_BYTE_CHANNEL_RECV.ru.md) · [Paired byte channel](STYX_RPC_BYTE_CHANNEL.md) · [Implementation](../src/styxrpc/module_ref_carrier.cpp)

```actionscript
port.recv([flags])
```

Read the next typed byte message from the carrier and decode its copied value, root reference or graph with live members. Omit `flags` or pass 0 for the ordinary wait. `channel.NOWAIT` returns `undefined` when the probe is empty. A queued `undefined` value has the same result. A malformed frame, unsupported attachment, wrong scope or failed carrier operation raises an error. A frame that fails to decode has already been consumed.

A graph's live slots are attached before return. Reads and assignments use the issuer's exact Qid and permission. To preserve a single root reference as a writable member, assign it to an own property. Assigning to a variable holding a root reference replaces that binding. Serialize calls on the carrier and close the original channel after use.

Pass `channel.SRECORD` for the complete record or `channel.SRECORD_DATA` for its body with the original tag. Either flag combines with `channel.NOWAIT`.

```actionscript
var result = port.recv();
var current = result[1]; // A decimal String for a published big.
```

[send](STYX_RPC_BYTE_CHANNEL_SEND.md) · [Limbo encoder](../../disVM/runtime/styx-named-api/pack.md) · [Running pair](../../lib/styxrpc/tests/flashvm/AGGREGATE.md)
