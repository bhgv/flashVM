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

[FVM_OK](../include/flashvm/flashvm.h#L44), [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47), [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46); callback при создании не вызываются.

[Объявление](../include/flashvm/graphics_device.h#L327).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_create_with_pipeline` | function | [include/flashvm/graphics_device.h:327](../include/flashvm/graphics_device.h#L327) |
| `FVM_GraphicsBackend` | struct | [include/flashvm/graphics_device.h:74](../include/flashvm/graphics_device.h#L74) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:38](../src/capi/graphics_device_internal.h#L38) |
| `FVM_GraphicsDeviceConfig` | struct | [include/flashvm/graphics_device.h:32](../include/flashvm/graphics_device.h#L32) |
| `FVM_GraphicsPipelineBackend` | struct | [include/flashvm/graphics_device.h:307](../include/flashvm/graphics_device.h#L307) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
