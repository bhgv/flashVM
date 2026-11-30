# styxrpc_named_srecord_read

[Русский](named_srecord_read.ru.md) · [Header](../include/styxrpc/named_srecord.h) · `StyxRpc::rpc`

```c
int styxrpc_named_srecord_read(const void *frame, size_t size, FVM_SUnified *view);
```

Pass exactly one complete `frame`, its byte `size` and writable `view` storage. The named-port check also validates declared sequence boundaries and nesting limits. Unknown nonzero tags are opaque.

Return one on success. The view borrows frame bytes. Return zero for invalid input and preserve `view`. There is no I/O or allocation.

[named_carrier_class](named_carrier_class.md) · [carrier_reserve_until](carrier_reserve_until.md) · [carrier_take_until](carrier_take_until.md) · [carrier_drop](carrier_drop.md)
