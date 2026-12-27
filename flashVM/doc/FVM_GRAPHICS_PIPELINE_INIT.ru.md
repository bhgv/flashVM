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

FVM_OK или FVM_INVALID_ARGUMENT. Выход при ошибке неизменен.

[Объявление](../include/flashvm/graphics_device.h#L319).
