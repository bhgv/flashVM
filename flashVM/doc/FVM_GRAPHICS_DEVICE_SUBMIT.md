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

[FVM_OK](../include/flashvm/flashvm.h#L44) on success, completed=count; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for bad kind,
size, token or range; [FVM_ERROR](../include/flashvm/flashvm.h#L45) if lost or a required surface is not
configured. Validation failures do not change completed or the device.
Once execution starts, the first provider failure stops the batch and
returns its status; completed records the exact successful prefix whose
effects remain committed. This is not a GPU-wide atomic transaction
or asynchronous execution.

[Declaration](../include/flashvm/graphics_device.h#L231).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_device_submit` | function | [include/flashvm/graphics_device.h:231](../include/flashvm/graphics_device.h#L231) |
| `FVM_GraphicsCommand` | struct | [include/flashvm/graphics_device.h:205](../include/flashvm/graphics_device.h#L205) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:60](../src/capi/graphics_device_internal.h#L60) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
