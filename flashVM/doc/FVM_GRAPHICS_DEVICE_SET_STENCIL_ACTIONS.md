# fvm_graphics_device_set_stencil_actions

[Русский](FVM_GRAPHICS_DEVICE_SET_STENCIL_ACTIONS.ru.md) · [Stencil](GRAPHICS_STENCIL.md)

```c
#include <flashvm/graphics_stencil.h>
FVM_Result fvm_graphics_device_set_stencil_actions(FVM_GraphicsDevice *device,
    FVM_GraphicsCull faces, FVM_GraphicsCompare compare, FVM_GraphicsStencilAction both_pass,
    FVM_GraphicsStencilAction depth_fail, FVM_GraphicsStencilAction stencil_fail);
```

Set the comparison and three update operations for the selected front/back faces. The face selector uses the existing [`FVM_GraphicsCull`](../include/flashvm/graphics_device.h#L254) values (NONE selects neither face; FRONT, BACK and FRONT_AND_BACK select the records to edit; it does not change culling). The comparison operates on masked reference and stored S8, in that order. The three operations are selected on both-pass, depth-fail, and depth-pass/stencil-fail respectively. Each must be an admitted [`FVM_GraphicsStencilAction`](../include/flashvm/graphics_stencil.h#L19). Invalid selectors return [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) before changing either face. Initial per-face values are ALWAYS and three KEEP actions. A successful edit preserves the other face, reference/masks, depth and color pipeline.

The device is borrowed, live, configured with the common reference D24S8 attachment, and accessed on the owner thread. Returns [`FVM_OK`](../include/flashvm/flashvm.h#L44) on success, [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) for invalid pointers/arguments, [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) if D24S8 is absent, or the device/surface error if unconfigured or lost. No allocation, blocking, provider dispatch, present or implicit drawing. Successful reconfigure and loss reset settings; failed configure retains them. This is a common CPU reference contract, not yet GPU compatibility. See [runnable C90 tutorial](../examples/embedding/graphics_depth/README.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_set_stencil_actions` | function | [include/flashvm/graphics_stencil.h:62](../include/flashvm/graphics_stencil.h#L62) |
| `FVM_GraphicsCompare` | enum | [include/flashvm/graphics_device.h:292](../include/flashvm/graphics_device.h#L292) |
| `FVM_GraphicsCull` | enum | [include/flashvm/graphics_device.h:254](../include/flashvm/graphics_device.h#L254) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsStencilAction` | enum | [include/flashvm/graphics_stencil.h:19](../include/flashvm/graphics_stencil.h#L19) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
