# styxrpc_named_srecord_unpack_container

[Русский](named_srecord_unpack_container.ru.md) · [Header](../include/styxrpc/named_srecord.h)

```c
int styxrpc_named_srecord_unpack_container(const void *input, size_t size, unsigned char **output, size_t *used);
```

Pass a single complete counted Vector or Structure S-record. The function validates CRCs, child order and typed descriptor syntax, then restores the adapter frame. Success returns one and sets `output` to a buffer for `free` and `used` to its length. Failure returns zero and preserves both outputs. The returned buffer contains descriptors and owns no leases. Link `StyxRpc::rpc`.
