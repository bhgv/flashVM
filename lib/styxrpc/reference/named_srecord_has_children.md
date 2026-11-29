# styxrpc_named_srecord_has_children

[Русский](named_srecord_has_children.ru.md) · [Header](../include/styxrpc/named_srecord.h)

```c
int styxrpc_named_srecord_has_children(unsigned long tag);
```

Pass a tag from the container profile. Returns one for sequence, vector or structure. The body of any of these schemas contains adjacent complete S-records. Performs no I/O or allocation. Link `StyxRpc::rpc`.
