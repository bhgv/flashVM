# fvm_stage3d_info

[English](FVM_STAGE3D_INFO.md) · [Архитектура Stage3D](AVM2_STAGE3D.ru.md) · [Учебный пример](../examples/actionscript/swf13_stage3d/README.ru.md)

Скопировать логическое состояние живого устройства Stage3D без выдачи нативного указателя.

## Синтаксис

```c
#include <flashvm/stage3d.h>
FVM_Result fvm_stage3d_info(FVM_Context *context, unsigned int index, FVM_GraphicsDeviceInfo *out);
```

Библиотека: flashvm.

## Параметры и время жизни

- context: заимствованный живой контекст VM, только из потока владельца вне выполнения скрипта, callback вывода, импорта и GC.
- index: индекс от нуля до текущего числа плоскостей минус один; см. [настройку](FVM_STAGE3D_CONFIGURE.ru.md). При нулевом числе все индексы недопустимы.
- out: записываемая структура с struct_size равным sizeof(*out). При успехе получает ширину/высоту в пикселях (ноль до настройки), логические байты, число буферов, флаг потери и номер показа. Владение не передаётся.

Вызов не создаёт Stage или контекст и не выполняет ActionScript. Состояние может измениться при следующем вызове владельца; снимок не является разрешением или идентификатором устройства.

## Результаты

- [FVM_OK](../include/flashvm/flashvm.h#L44): снимок скопирован.
- [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49): нет живого контекста (до создания, после dispose или замены).
- [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47): недопустимы контекст, индекс, результат, размер или фаза жизненного цикла. При ошибке out сохраняется.

## Пример

```c
FVM_GraphicsDeviceInfo info;
info.struct_size = sizeof(info);
if (fvm_stage3d_info(context, 0, &info) == FVM_OK && info.width)
{
    /* Проверить размеры и выделить буфер readback. */
}
```

[Readback](FVM_STAGE3D_READBACK.ru.md) · [Информация устройства](FVM_GRAPHICS_DEVICE_INFO.ru.md) · [Реализация](../src/capi/stage3d_c.cpp).

[fvm_stage3d_memory](FVM_STAGE3D_MEMORY.ru.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:381](../src/core/runtime.hpp#L381) |
| `FVM_GraphicsDeviceInfo` | struct | [include/flashvm/graphics_device.h:42](../include/flashvm/graphics_device.h#L42) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage3d_info` | function | [include/flashvm/stage3d.h:20](../include/flashvm/stage3d.h#L20) |
| `fvm_stage3d_memory` | function | [include/flashvm/stage3d.h:27](../include/flashvm/stage3d.h#L27) |
<!-- source-links:end -->
