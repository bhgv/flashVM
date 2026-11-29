# Styxnamed.unpack

[Русский](unpack.ru.md) · [Guide](../STYX-NAMED-VALUES.md) · [Declaration](../../module/styxnamed.m) · [Implementation](../../limbo/styxnamed.b)

Include `sys.m` and `styxnamed.m`. Load and initialize Styxnamed.

```limbo
unpack(frame: array of byte): ref Message
```

Decode one byte array. The argument must be a complete named frame. The result is an owned Message. Attaching an exact descriptor may perform I/O and fail for a stale or foreign scope. Close all attached module references after use. Malformed data raises an exception. Serialize calls using the same live attachment.

For `chan of array of byte` used with FlashVM, follow the [carrier contract](../../../flashVM/doc/STYX_RPC_REF_CHANNEL.md). Named registry cells use the named port, which retains them through matching or buffering until adoption.

```limbo
message := named->unpack(<-input); # Decode bytes from a typed channel.
```

[Paired example](../../../lib/styxrpc/tests/flashvm/AGGREGATE.md)
