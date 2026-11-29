# Reference channel recv

[Русский](STYX_RPC_REF_CHANNEL_RECV.ru.md)

[vfs.refChannel](STYX_RPC_REF_CHANNEL.md) · [Implementation](../src/styxrpc/module_ref_carrier.cpp)

```actionscript
refs.recv([flags])
```

Read the next byte array from the carrier and adopt its exact export
reference on the same pair. Omit `flags` or pass 0 for the carrier's
ordinary wait. `channel.NOWAIT` returns `undefined` on a successful empty
probe. A malformed descriptor, unsupported kind, wrong scope or failed
carrier operation raises an error. A failed decode happens after the
carrier consumed that message. Value I/O checks the issuer's exact Qid
and permissions.

Assign the result to an own property for a writable live binding.
Assigning a new value to a variable that received the reference replaces
the local binding. Serialize operations on the same carrier. Close the
underlying channel when no further messages are needed.

```actionscript
var result = [];
result.total = refs.recv();
var current = result.total; // An exact decimal String for a published big.
```

[send](STYX_RPC_REF_CHANNEL_SEND.md) · [Running pair](../../lib/styxrpc/tests/flashvm/NAMED_FIELDS.md)
