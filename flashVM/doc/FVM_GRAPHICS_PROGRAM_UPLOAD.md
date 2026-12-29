# fvm_graphics_program_upload

[Русский](FVM_GRAPHICS_PROGRAM_UPLOAD.ru.md) · [AGAL](GRAPHICS_PROGRAM.md) · [Tutorial](../examples/embedding/graphics_program/README.md)

## Syntax

```c
#include <flashvm/graphics_program.h>
FVM_Result fvm_graphics_program_upload(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle, const void *vertex, size_t vertex_bytes, const void *fragment, size_t fragment_bytes);
```

Decode and link one exact pair, atomically replacing its prior plans.

- `device`, `handle`: live same-device program.
- `vertex`, `fragment`: non-null borrowed AGAL1 byte spans, stage 0 and 1 respectively.
- `vertex_bytes`, `fragment_bytes`: exact span lengths in bytes, header plus 1–200 records, no trailing bytes.

[FVM_OK](../include/flashvm/flashvm.h#L44) publishes both; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) rejects wrong/stale token, invalid spans, registers, lane initialization or missing varying lanes. [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) rejects unsupported version/instruction or indirect source outside the relative vertex vc subset; [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) if the final retained pair would exceed the shared byte budget or bounded scratch allocation fails. Sources are needed only until return. No provider invocation; retained bytes update only on success (exact pair size since 0.2802). No partial upload.

Owner thread only; synchronous, no transfer of device ownership. Native C API since v0.2690; not tied to a SWF version.

## Example

```c
fvm_graphics_program_upload(device, program, vertex, sizeof(vertex), fragment, sizeof(fragment));
```

The complete tutorial checks return status and destroys the device.

**0.2779:** [AGAL wrap U/V](AVM2_STAGE3D_WRAP.md) — SWF24/FP13, independent axes for 2D; dynamic setSamplerStateAt and GPU remain open.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_program_upload` | function | [include/flashvm/graphics_program.h:70](../include/flashvm/graphics_program.h#L70) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
