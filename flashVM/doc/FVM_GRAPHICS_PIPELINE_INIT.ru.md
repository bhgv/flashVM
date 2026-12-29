# fvm_graphics_pipeline_init

[English](FVM_GRAPHICS_PIPELINE_INIT.md) · [Графическое устройство](GRAPHICS_DEVICE.ru.md) · [Учебный пример](../examples/embedding/graphics_device/README.ru.md).

Инициализировать общий нативный снимок pipeline.

## Синтаксис

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_pipeline_init(FVM_GraphicsPipelineState *out, unsigned int width, unsigned int height);
```

Библиотека: flashvm.

## Параметры, владение и ограничения

out: записываемая структура. width/height: положительные размеры до 4096 пикселей. Полный viewport, scissor выключен, без cull, replace, depth выключен, compare always, все каналы. Это нативные умолчания, не исторические Stage3D.

Один поток владельца; запрещён рекурсивный вход из callback. Это договор нативного состояния, пока не draw/pipeline Stage3D: нет шейдеров, depth attachment, аппаратного GPU или обещания точных API Adobe.

## Результат и ошибки

[FVM_OK](../include/flashvm/flashvm.h#L44) или [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47). Выход при ошибке неизменен.

[Объявление](../include/flashvm/graphics_device.h#L319).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_pipeline_init` | function | [include/flashvm/graphics_device.h:372](../include/flashvm/graphics_device.h#L372) |
| `FVM_GraphicsPipelineState` | struct | [include/flashvm/graphics_device.h:334](../include/flashvm/graphics_device.h#L334) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
