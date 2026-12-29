# fvm_graphics_device_set_pipeline

[English](FVM_GRAPHICS_DEVICE_SET_PIPELINE.md) · [Графическое устройство](GRAPHICS_DEVICE.ru.md) · [Учебный пример](../examples/embedding/graphics_device/README.ru.md).

Проверить и опубликовать копируемое состояние pipeline.

## Синтаксис

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_set_pipeline(FVM_GraphicsDevice *device, const FVM_GraphicsPipelineState *state);
```

Библиотека: flashvm.

## Параметры, владение и ограничения

device: настроенное активное устройство с расширением. state: снимок точного размера; viewport положителен; включённый scissor положительный или канонический нулевой и внутри backbuffer; флаги точно 0/1; закрытые cull/blend/compare и маска RGBA. Выключенный scissor канонизируется по viewport. Callback заимствует копию до возврата и обязан сохранить прежнее состояние при отказе. Кодированные [пары множителей](FVM_GRAPHICS_DEVICE_SET_BLEND_FACTORS.ru.md) разрешены только для общего эталонного draw; callback получает старый REPLACE, общий снимок сохраняет пару.

Один поток владельца; запрещён рекурсивный вход из callback. Это договор нативного состояния, пока не draw/pipeline Stage3D: нет шейдеров, depth attachment, аппаратного GPU или обещания точных API Adobe.

## Результат и ошибки

[FVM_OK](../include/flashvm/flashvm.h#L44); [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при неверном входе; [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) без расширения/при отказе провайдера (depth CPU отсутствует); [FVM_ERROR](../include/flashvm/flashvm.h#L45) при потере/без настройки; иной статус провайдера. Прежнее состояние при ошибке сохраняется.

[Объявление](../include/flashvm/graphics_device.h#L336).

[culling](FVM_GRAPHICS_DEVICE_SET_CULLING.ru.md) · [color_mask](FVM_GRAPHICS_DEVICE_SET_COLOR_MASK.ru.md) · [scissor_rect](FVM_GRAPHICS_DEVICE_SET_SCISSOR_RECT.ru.md).

При выбранной [нативной области текстуры](GRAPHICS_RENDER_TARGET.ru.md) операции clear/draw, pipeline и depth/stencil обращаются к этой цели. Readback читает front, успешные present и configure завершают область.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_device_set_pipeline` | function | [include/flashvm/graphics_device.h:362](../include/flashvm/graphics_device.h#L362) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsPipelineState` | struct | [include/flashvm/graphics_device.h:307](../include/flashvm/graphics_device.h#L307) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
