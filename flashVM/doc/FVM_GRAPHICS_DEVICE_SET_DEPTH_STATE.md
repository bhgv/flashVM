# fvm_graphics_device_set_depth_state

[Русский](FVM_GRAPHICS_DEVICE_SET_DEPTH_STATE.ru.md) · [Concept](GRAPHICS_DEPTH.md)

```c
#include <flashvm/graphics_depth.h>
FVM_Result fvm_graphics_device_set_depth_state(FVM_GraphicsDevice *device,
    int test, int write, FVM_GraphicsCompare compare);
```

Edit only depth test, write, and compare in current canonical state, using configured defaults if none. Test/write exact 0/1 and compare one of eight selectors. Reference drawing requires D24S8 whenever either is enabled. Provider rejection preserves every previous field. Test disabled with write enabled writes surviving fragment depth unconditionally. Discard preserves both depth and color; stencil unchanged.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_set_depth_state` | function | [include/flashvm/graphics_depth.h:61](../include/flashvm/graphics_depth.h#L61) |
| `FVM_GraphicsCompare` | enum | [include/flashvm/graphics_device.h:292](../include/flashvm/graphics_device.h#L292) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:60](../src/capi/graphics_device_internal.h#L60) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
