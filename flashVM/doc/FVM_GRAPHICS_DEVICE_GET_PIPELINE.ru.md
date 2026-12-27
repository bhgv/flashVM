# fvm_graphics_device_get_pipeline

[English](FVM_GRAPHICS_DEVICE_GET_PIPELINE.md) · [Графическое устройство](GRAPHICS_DEVICE.ru.md) · [Учебный пример](../examples/embedding/graphics_device/README.ru.md).

Скопировать последний принятый снимок pipeline.

## Синтаксис

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_get_pipeline(const FVM_GraphicsDevice *device, FVM_GraphicsPipelineState *out);
```

Библиотека: flashvm.

## Параметры, владение и ограничения

device: живое устройство владельца. out: записываемый struct_size=sizeof(*out). Снимок без callback; успешный configure, потеря и восстановление аннулируют прежнее состояние.

Один поток владельца; запрещён рекурсивный вход из callback. Это договор нативного состояния, пока не draw/pipeline Stage3D: нет шейдеров, depth attachment, аппаратного GPU или обещания точных API Adobe.

## Результат и ошибки

FVM_OK, FVM_INVALID_ARGUMENT для null/неверного размера, FVM_UNSUPPORTED без расширения, FVM_ERROR при потере, FVM_NOT_FOUND до set. Выход при ошибке неизменен.

[Объявление](../include/flashvm/graphics_device.h#L344).
