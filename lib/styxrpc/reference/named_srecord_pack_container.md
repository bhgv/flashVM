# styxrpc_named_srecord_pack_container

[Русский](named_srecord_pack_container.ru.md) · [Header](../include/styxrpc/named_srecord.h)

```c
int styxrpc_named_srecord_pack_container(const void *input, size_t size, unsigned char **output, size_t *used);
```

Pass a single counted legacy Vector or Structure frame. The function validates the existing typed fields and frames each child. On success, returns one and sets `output` to a buffer owned by the caller for `free`, with its length in `used`. On malformed input, quota failure or allocation failure it returns zero and preserves both outputs. Link `StyxRpc::rpc`.
