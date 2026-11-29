# styxrpc_module_ref_value_valid

[Русский](module_ref_value_valid.ru.md)

[Module references](module_refs.md) · [Declaration](../include/styxrpc/module_ref.h#L52) · [Implementation](../protocol/module_ref.c#L71)

Link `StyxRpc::rpc`.

```c
#include <styxrpc/module_ref.h>

int styxrpc_module_ref_value_valid(unsigned kind, const void *bytes, size_t size);
```


Check whether `size` bytes at `bytes` encode one complete scalar of
`kind`. Return 1 on success or 0 for a missing buffer, unknown kind,
incorrect width, malformed length, unknown text tag or invalid UTF-8.
`bytes` is only borrowed during the call. This check does no I/O. The
[wire reference](module_refs.md#frame-layout) specifies both numeric
widths and the counted string representation.

```c
const unsigned char word[] = {4, 0, 2, 'o', 'k'};
int valid = styxrpc_module_ref_value_valid(STYXRPC_MODULE_REF_STRING, word, sizeof(word));
/* valid == 1. The tag and the big-endian count include two UTF-8 bytes. */
```

[Capacity](module_ref_value_size.md) · [Write checked bytes](module_ref_write_bytes_until.md)
