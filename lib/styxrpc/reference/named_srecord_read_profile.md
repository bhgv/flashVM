# styxrpc_named_srecord_read_profile

[Русский](named_srecord_read_profile.ru.md) · [Header](../include/styxrpc/named_srecord.h)

```c
int styxrpc_named_srecord_read_profile(const void *frame, size_t size, int containers, FVM_SUnified *view);
```

Pass one counted `frame` and writable `view`. Set `containers` to zero for the original unified profile or nonzero to verify the typed container schemas. Success returns one and publishes a view that borrows frame bytes. Invalid input returns zero and preserves `view`. No allocation or I/O. Link `StyxRpc::rpc`.
