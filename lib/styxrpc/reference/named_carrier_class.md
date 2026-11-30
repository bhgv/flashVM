# styxrpc_named_carrier_class

[Русский](named_carrier_class.ru.md) · [Header](../include/styxrpc/named_srecord.h) · [Implementation](../src/named_srecord.c) · [Named service](named_channel.md) · `StyxRpc::rpc`

```c
#include <styxrpc/named_srecord.h>
int styxrpc_named_carrier_class(const void *frame, size_t size);
```

Validate one complete named S-record of at most 8192 bytes with the nested profile. The caller keeps ownership of the stable frame buffer. Returns 0 for an invalid frame or a carrier ticket, 1 for a frame that needs no named-cell handoff, and 2 for one that must be reserved with the issuer. Performs no I/O.
