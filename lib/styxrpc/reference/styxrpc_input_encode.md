# styxrpc_input_encode

[Русский](styxrpc_input_encode.ru.md) · [DVI1](../INPUT_STREAM.md)

## Syntax

```c
#include "styxrpc/input_stream.h"
int styxrpc_input_encode(const StyxRpcInputEvent *event, void *bytes, size_t size);
```

## Contract

event is a borrowed initialized event; bytes is writable storage, size exactly 64. Encodes individual fields, not the native struct image. Returns 1 on success, 0 for NULL, wrong size, invalid kind, phase, flags, reserved fields or UTF-8. Failure preserves output. No I/O, allocation, blocking or permission change. Thread-safe with independent buffers. Available in the C SDK.

## Example

```c
StyxRpcInputEvent event = {0};
unsigned char bytes[STYXRPC_INPUT_BYTES];
event.kind = STYXRPC_INPUT_RESET;
if (!styxrpc_input_encode(&event, bytes, sizeof(bytes))) return 1;
```

[Runnable test](../../../disVM/native/media/tests/input_wire.c) · [Header](../include/styxrpc/input_stream.h) · [Implementation](../protocol/input_stream.c)
