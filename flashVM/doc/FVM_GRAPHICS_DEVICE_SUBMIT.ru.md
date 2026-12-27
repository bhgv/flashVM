# fvm_graphics_device_submit

[English](FVM_GRAPHICS_DEVICE_SUBMIT.md) · [Устройство](GRAPHICS_DEVICE.ru.md) · [Учебный пример](../examples/embedding/graphics_device/README.ru.md).

Проверить и синхронно исполнить пакет нативных команд, используя те же
C API и тот же провайдер, что при одиночных вызовах.

## Синтаксис

```c
#include <flashvm/graphics_device.h>
FVM_Result fvm_graphics_device_submit(FVM_GraphicsDevice *device,
    const FVM_GraphicsCommand *commands, size_t count, size_t *completed);
```

Библиотека: flashvm.

## Параметры

- device — живое активное графическое устройство потока владельца.
- commands — неизменяемый массив из count записей. Каждая имеет точный
  struct_size и вид CLEAR, UPLOAD, PRESENT или FINISH. Для CLEAR задаётся
  args.color; UPLOAD содержит args.upload: токен, смещение и длину в байтах,
  адрес читаемых данных. Для PRESENT/FINISH union игнорируется.
- count — количество команд, до 65535; ноль допускает null commands.
- completed — необязательный выход: число полностью завершённых команд.

Массив и данные заимствуются только до возврата. Все записи и диапазоны
проверяются до первого вызова провайдера. Команды не создают/удаляют буферы,
не меняют размеры поверхности и не теряют контекст; эти операции вызываются
отдельно, вне пакета. Вызов только из потока владельца, без повторного входа.

## Результат

[FVM_OK](../include/flashvm/flashvm.h#L44) при успехе, completed=count; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) при неверном виде,
размере, токене или диапазоне; [FVM_ERROR](../include/flashvm/flashvm.h#L45) для потерянного устройства или
необходимой, но не настроенной поверхности. Ошибка проверки не меняет
completed и устройство. После начала исполнения первый отказ провайдера
останавливает пакет и возвращает его статус; completed содержит точный
успешный префикс, эффекты которого сохраняются. Никакой общей атомарной
GPU-транзакции и фонового исполнения не заявлено.

[Объявление](../include/flashvm/graphics_device.h#L231).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_device_submit` | function | [include/flashvm/graphics_device.h:231](../include/flashvm/graphics_device.h#L231) |
| `FVM_GraphicsCommand` | struct | [include/flashvm/graphics_device.h:205](../include/flashvm/graphics_device.h#L205) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:30](../src/capi/graphics_device_internal.h#L30) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
