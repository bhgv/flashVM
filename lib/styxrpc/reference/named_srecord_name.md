# styxrpc_named_srecord_name

[Русский](named_srecord_name.ru.md) · [Header](../include/styxrpc/named_srecord.h) · `StyxRpc::rpc`

```c
const char *styxrpc_named_srecord_name(unsigned long tag);
```

Pass a direction-local numeric `tag` of a named port. Returns a borrowed stable string for a built-in schema, or NULL for an unknown or reserved tag. Callers may share the immutable result across threads. There is no I/O or allocation.
