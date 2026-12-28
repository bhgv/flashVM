# fvm_graphics_device_set_depth_state

[English](FVM_GRAPHICS_DEVICE_SET_DEPTH_STATE.md) · [Обзор](GRAPHICS_DEPTH.ru.md)

```c
#include <flashvm/graphics_depth.h>
FVM_Result fvm_graphics_device_set_depth_state(FVM_GraphicsDevice *device,
    int test, int write, FVM_GraphicsCompare compare);
```

Изменить только depth test, write и compare в текущем каноническом состоянии, при отсутствии взять defaults. Test/write строго 0/1, compare один из восьми селекторов. Эталонный draw требует D24S8 при любом включённом флаге. Отказ провайдера сохраняет все прежние поля. Test выключен и write включён — безусловно писать глубину выжившего фрагмента. Discard сохраняет цвет и глубину, stencil прежний.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_set_depth_state` | function | [include/flashvm/graphics_depth.h:61](../include/flashvm/graphics_depth.h#L61) |
| `FVM_GraphicsCompare` | enum | [include/flashvm/graphics_device.h:292](../include/flashvm/graphics_device.h#L292) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
