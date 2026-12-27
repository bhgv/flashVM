# fvm_graphics_device_create_with_pipeline

[English](FVM_GRAPHICS_DEVICE_CREATE_WITH_PIPELINE.md) · [Графическое устройство](GRAPHICS_DEVICE.ru.md) · [Учебный пример](../examples/embedding/graphics_device/README.ru.md).

Создать устройство с отдельным ABI провайдера pipeline.

## Синтаксис

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_create_with_pipeline(const FVM_GraphicsDeviceConfig *config, const FVM_GraphicsBackend *backend, const FVM_GraphicsPipelineBackend *pipeline, void *state, FVM_GraphicsDevice **out);
```

Библиотека: flashvm.

## Параметры, владение и ограничения

config: точные пределы; backend: прежний ABI v1; pipeline: точные размер/версия и callback configure_state. Обе таблицы копируются, один state передаётся при успехе. out: записываемый указатель; владение и выход при ошибке неизменны.

Один поток владельца; запрещён рекурсивный вход из callback. Это договор нативного состояния, пока не draw/pipeline Stage3D: нет шейдеров, depth attachment, аппаратного GPU или обещания точных API Adobe.

## Результат и ошибки

FVM_OK, FVM_INVALID_ARGUMENT, FVM_OUT_OF_MEMORY; callback при создании не вызываются.

[Объявление](../include/flashvm/graphics_device.h#L327).
