# fvm_graphics_device_submit

[Русский](FVM_GRAPHICS_DEVICE_SUBMIT.ru.md) · [Device](GRAPHICS_DEVICE.md) · [Tutorial](../examples/embedding/graphics_device/README.md).

Validate and execute a synchronous native command batch through the same
C API and provider used by individual calls.

## Synopsis

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_submit(FVM_GraphicsDevice *device,
    const FVM_GraphicsCommand *commands, size_t count, size_t *completed);
```

Library: flashvm.

## Parameters

- device: live active owner-thread graphics device.
- commands: immutable count records. Each has exact struct_size and
  kind CLEAR, UPLOAD, PRESENT or FINISH. CLEAR uses args.color;
  UPLOAD uses args.upload with token, byte offset and length, and readable
  data pointer. PRESENT and FINISH ignore the union.
- count: command count, at most 65535; zero permits null commands.
- completed: optional output for the number of successfully completed commands.

Array and data are borrowed only until return. All records and ranges are
validated before the first provider call. Commands do not create/dispose
buffers, resize or lose the context; perform those operations separately
outside the batch. Owner thread only, no recursive entry.

## Returns

FVM_OK on success, completed=count; FVM_INVALID_ARGUMENT for bad kind,
size, token or range; FVM_ERROR if lost or a required surface is not
configured. Validation failures do not change completed or the device.
Once execution starts, the first provider failure stops the batch and
returns its status; completed records the exact successful prefix whose
effects remain committed. This is not a GPU-wide atomic transaction
or asynchronous execution.

[Declaration](../include/flashvm/graphics_device.h#L231).
