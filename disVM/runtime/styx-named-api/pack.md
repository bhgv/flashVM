# Styxnamed.pack

[Русский](pack.ru.md) · [Guide](../STYX-NAMED-VALUES.md) · [Declaration](../../module/styxnamed.m) · [Implementation](../../limbo/styxnamed.b)

Include `sys.m` and `styxnamed.m`. Load and initialize Styxnamed.

```limbo
pack(message: ref Message): array of byte
```

Encode a non-nil initialized Message into a new owned byte array. Invalid shape, closed attached descriptors or a message beyond the named frame bound raise an exception. Packing can read a live descriptor to obtain the exact fields; it does not transmit the array. Keep attached publications alive through the downstream operation.

For `chan of array of byte` used with FlashVM, follow the [carrier contract](../../../flashVM/doc/STYX_RPC_REF_CHANNEL.md). Named registry cells use the named port, which retains them through matching or buffering until adoption.

```limbo
output <-= named->pack(message); # Send the owned bytes through a typed channel.
```

[Paired example](../../../lib/styxrpc/tests/flashvm/AGGREGATE.md)
