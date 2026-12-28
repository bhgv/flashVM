# fvm_graphics_device_set_blend_factors

[English](FVM_GRAPHICS_DEVICE_SET_BLEND_FACTORS.md) · [Состояние pipeline](FVM_GRAPHICS_DEVICE_SET_PIPELINE.ru.md) · [Stage3D](AVM2_CONTEXT3D_PIPELINE.ru.md)

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_set_blend_factors(FVM_GraphicsDevice *device,
    FVM_GraphicsBlendFactor source, FVM_GraphicsBlendFactor destination);
```

Устанавливает независимые множители источника и назначения для последующих
вызовов общего эталонного рисования. Оба аргумента — одно из десяти значений
[`FVM_GraphicsBlendFactor`](../include/flashvm/graphics_device.h#L265): [`FVM_GRAPHICS_FACTOR_ZERO`](../include/flashvm/graphics_device.h#L267), [`FVM_GRAPHICS_FACTOR_ONE`](../include/flashvm/graphics_device.h#L268),
цвет или alpha источника/назначения, либо их дополнение до единицы.
Для RGB и alpha используется одна пара множителей. Эталон FlashVM допускает
все 100 комбинаций.

Результат — сумма произведений соответствующих исходных компонент источника
и назначения на множители. Нормированный источник ограничен до смешивания,
назначение RGBA8; сумма ограничивается и округляется до RGBA8 перед маской
записи. Это не прежняя композиция прямой alpha SOURCE_OVER. ONE/ZERO эквивалентна
замене. При пограничном округлении возможна разница в один младший бит
с другими рендерерами; совпадение с Adobe и GPU пока не проверено.

Устройство заимствовано, живое, настроено; вызов выполняется в потоке владельца.
Нет выделения, изменения поверхности, present, удержания аргументов или
изменения размера ABI. [`FVM_OK`](../include/flashvm/flashvm.h#L44) публикует принятое состояние,
[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) отклоняет неверные аргументы, [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) —
провайдера без общего reference draw; прочие ошибки передаются вызывающему.
При отказе прежнее состояние сохраняется. В снимке [`FVM_GraphicsPipelineState`](../include/flashvm/graphics_device.h#L307)
пара кодируется как [`FVM_GRAPHICS_BLEND_FACTORS_BASE`](../include/flashvm/graphics_device.h#L286) + source *
[`FVM_GRAPHICS_FACTOR_COUNT`](../include/flashvm/graphics_device.h#L279) + destination; код можно восстановить через
set_pipeline. Callback получает старый REPLACE: множители применяет общий
эталонный растеризатор. Другие изменения сохраняют пару, успешная
перенастройка поверхности или потеря контекста её аннулируют до режима замены.

Справка: [AIR Context3DBlendFactor](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/Context3DBlendFactor.html).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_GRAPHICS_BLEND_FACTORS_BASE` | enum constant | [include/flashvm/graphics_device.h:286](../include/flashvm/graphics_device.h#L286) |
| `fvm_graphics_device_set_blend_factors` | function | [include/flashvm/graphics_device.h:385](../include/flashvm/graphics_device.h#L385) |
| `FVM_GRAPHICS_FACTOR_COUNT` | macro / define | [include/flashvm/graphics_device.h:279](../include/flashvm/graphics_device.h#L279) |
| `FVM_GRAPHICS_FACTOR_ONE` | enum constant | [include/flashvm/graphics_device.h:268](../include/flashvm/graphics_device.h#L268) |
| `FVM_GRAPHICS_FACTOR_ZERO` | enum constant | [include/flashvm/graphics_device.h:267](../include/flashvm/graphics_device.h#L267) |
| `FVM_GraphicsBlendFactor` | enum | [include/flashvm/graphics_device.h:265](../include/flashvm/graphics_device.h#L265) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:40](../src/capi/graphics_device_internal.h#L40) |
| `FVM_GraphicsPipelineState` | struct | [include/flashvm/graphics_device.h:307](../include/flashvm/graphics_device.h#L307) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
