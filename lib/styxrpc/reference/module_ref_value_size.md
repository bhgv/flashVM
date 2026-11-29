# styxrpc_module_ref_value_size

[Русский](module_ref_value_size.ru.md)

[Module references](module_refs.md) · [Declaration](../include/styxrpc/module_ref.h#L47) · [Implementation](../protocol/module_ref.c#L54)

Link `StyxRpc::rpc`.

```c
#include <styxrpc/module_ref.h>

size_t styxrpc_module_ref_value_size(unsigned kind);
```


Return the minimum buffer capacity for a complete read, also used as the
published VFS extent. Pass `STYXRPC_MODULE_REF_INT` (4 bytes),
`STYXRPC_MODULE_REF_BIG` (8 bytes) or `STYXRPC_MODULE_REF_STRING`
(1027 bytes). Unknown kinds return zero. This pure function performs no
I/O. The actual string record can be shorter.

```c
size_t capacity = styxrpc_module_ref_value_size(STYXRPC_MODULE_REF_STRING);
if (capacity == STYXRPC_MODULE_REF_STRING_SIZE) {
    /* Use this capacity for a string read at offset zero. */
}
```

[Read a value](module_ref_read_bytes_until.md) · [Validate bytes](module_ref_value_valid.md)
