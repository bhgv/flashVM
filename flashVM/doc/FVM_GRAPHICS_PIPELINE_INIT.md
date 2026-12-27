# fvm_graphics_pipeline_init

[Русский](FVM_GRAPHICS_PIPELINE_INIT.ru.md) · [Graphics device](GRAPHICS_DEVICE.md) · [Tutorial](../examples/embedding/graphics_device/README.md).

Initialize a generic native pipeline snapshot.

## Synopsis

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_pipeline_init(FVM_GraphicsPipelineState *out, unsigned int width, unsigned int height);
```

Library: flashvm.

## Parameters, ownership and limits

out: writable structure. width/height: positive side lengths, each at most 4096 pixels. Sets full viewport, scissor disabled, cull none, replace blending, depth disabled, compare always, all color channels. This is native default state, not Stage3D historical defaults.

One owner thread; no recursive callback entry. This is a native state contract, not Stage3D drawing/pipeline yet: no shaders, depth attachment, physical GPU or Adobe API parity claim.

## Returns and errors

[FVM_OK](../include/flashvm/flashvm.h#L44) or [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47). Output stays unchanged on error.

[Declaration](../include/flashvm/graphics_device.h#L319).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_pipeline_init` | function | [include/flashvm/graphics_device.h:319](../include/flashvm/graphics_device.h#L319) |
| `FVM_GraphicsPipelineState` | struct | [include/flashvm/graphics_device.h:284](../include/flashvm/graphics_device.h#L284) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
