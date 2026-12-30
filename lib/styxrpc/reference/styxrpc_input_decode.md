# styxrpc_input_decode

[Русский](styxrpc_input_decode.ru.md) · [DVI1](../INPUT_STREAM.md)

## Syntax

```c
#include "styxrpc/input_stream.h"
int styxrpc_input_decode(const void *bytes, size_t size, StyxRpcInputEvent *event);
```

## Contract

bytes is borrowed storage, size exactly 64; event is a writable struct. Checks the magic and decodes into a temporary structure. Returns 1 on success, 0 for NULL, wrong size, invalid kind, phase, flags, reserved fields or UTF-8. Failure preserves output. No I/O, allocation, blocking or permission change. Thread-safe with independent buffers. Available in the C SDK.

## Example

```c
StyxRpcInputEvent event = {0};
unsigned char bytes[STYXRPC_INPUT_BYTES];
event.kind = STYXRPC_INPUT_RESET;
if (!styxrpc_input_encode(&event, bytes, sizeof(bytes))) return 1;
if (!styxrpc_input_decode(bytes, sizeof(bytes), &event)) return 1;
```

[Runnable test](../../../disVM/native/media/tests/input_wire.c) · [Header](../include/styxrpc/input_stream.h) · [Implementation](../protocol/input_stream.c)
