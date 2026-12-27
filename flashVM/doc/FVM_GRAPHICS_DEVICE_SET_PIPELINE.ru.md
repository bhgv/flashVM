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

device: настроенное активное устройство с расширением. state: снимок точного размера; viewport и включённый scissor положительные и внутри backbuffer; флаги точно 0/1; закрытые cull/blend/compare и маска RGBA. Выключенный scissor канонизируется по viewport. Callback заимствует копию до возврата и обязан сохранить прежнее состояние при отказе.

Один поток владельца; запрещён рекурсивный вход из callback. Это договор нативного состояния, пока не draw/pipeline Stage3D: нет шейдеров, depth attachment, аппаратного GPU или обещания точных API Adobe.

## Результат и ошибки

FVM_OK; FVM_INVALID_ARGUMENT при неверном входе; FVM_UNSUPPORTED без расширения/при отказе провайдера (depth CPU отсутствует); FVM_ERROR при потере/без настройки; иной статус провайдера. Прежнее состояние при ошибке сохраняется.

[Объявление](../include/flashvm/graphics_device.h#L336).
