# fvm_graphics_program_upload

[English](FVM_GRAPHICS_PROGRAM_UPLOAD.md) · [AGAL](GRAPHICS_PROGRAM.ru.md) · [Tutorial](../examples/embedding/graphics_program/README.ru.md)

## Синтаксис

```c
#include <flashvm/graphics_program.h>
FVM_Result fvm_graphics_program_upload(FVM_GraphicsDevice *device, FVM_GraphicsHandle handle, const void *vertex, size_t vertex_bytes, const void *fragment, size_t fragment_bytes);
```

Декодирует и связывает точную пару, атомарно заменяя предыдущие планы.

- `device`, `handle`: живая программа этого устройства.
- `vertex`, `fragment`: ненулевые заимствованные диапазоны AGAL1, стадии 0 и 1 соответственно.
- `vertex_bytes`, `fragment_bytes`: точные длины в байтах, заголовок и 1–200 команд, без хвоста.

[FVM_OK](../include/flashvm/flashvm.h#L44) публикует оба; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) отклоняет неверный/старый токен, диапазоны, регистры, неинициализированные компоненты или отсутствующий varying. [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) для неподдержанной версии/команды или косвенного источника вне подмножества vc вершины; [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) при нехватке итогового бюджета либо отказе выделения рабочей пары. Источник нужен до возврата. Нет вызова провайдера, удерживаемые байты меняются только при успехе (с 0.2802 точный размер пары). Частичной загрузки нет.

Только поток владельца; синхронный вызов, нет передачи прав владения вызывающему. Доступно в нативном C API v0.2690; не привязано к версии SWF.

## Пример

```c
fvm_graphics_program_upload(device, program, vertex, sizeof(vertex), fragment, sizeof(fragment));
```

Полный пример проверяет код возврата и освобождает устройство.

**0.2779:** [AGAL wrap U/V](AVM2_STAGE3D_WRAP.ru.md) — SWF24/FP13, независимые оси, 2D; динамический setSamplerStateAt и GPU остаются открыты.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_program_upload` | function | [include/flashvm/graphics_program.h:70](../include/flashvm/graphics_program.h#L70) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:62](../src/capi/graphics_device_internal.h#L62) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
