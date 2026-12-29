# fvm_graphics_buffer_create_typed

[English](FVM_GRAPHICS_BUFFER_CREATE_TYPED.md) · [Графическое устройство](GRAPHICS_DEVICE.ru.md) · [Учебный пример](../examples/embedding/graphics_buffers/README.ru.md)

Выделить нулевой буфер геометрии с неизменяемой разметкой.

## Синтаксис

```c
#include <flashvm/graphics_buffer.h>
FVM_Result fvm_graphics_buffer_create_typed(FVM_GraphicsDevice *device,
    FVM_GraphicsBufferKind kind, size_t count, unsigned int components, FVM_GraphicsHandle *out);
```

Библиотека: flashvm.

## Параметры, владение и ограничения

- device: заимствованное живое устройство потока владельца.
- kind: [FVM_GRAPHICS_BUFFER_VERTEX_F32](../include/flashvm/graphics_buffer.h#L21) (плотный IEEE binary32) или [FVM_GRAPHICS_BUFFER_INDEX_U16](../include/flashvm/graphics_buffer.h#L22) (плотный unsigned 16-bit); RAW здесь не допускается.
- count: положительное число элементов (вершин либо индексов).
- components: 1..64 для вершин, строго один для индексов. Шаг соответственно components*4 или 2 байта.
- out: записываемый токен, при отказе не меняется. Устройство владеет выделением; для удаления применять существующую [fvm_graphics_buffer_dispose](../include/flashvm/graphics_device.h#L160).

Только поток владельца; не входить повторно из callback провайдера. Нативный API независим от профиля SWF; привязка типизированных буферов AS3 описана в [буферах геометрии Stage3D](AVM2_STAGE3D_BUFFERS.ru.md).

## Результаты

[FVM_OK](../include/flashvm/flashvm.h#L44) публикует типизированный токен. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — ошибочные тип, число, указатели, разметка либо объём свыше [FVM_GRAPHICS_DEVICE_MAX_BYTES](../include/flashvm/graphics_device.h#L15). [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) — бюджет/предел ресурсов или отказ выделения. [FVM_ERROR](../include/flashvm/flashvm.h#L45) возможен для потерянного устройства или отказа провайдера; прочие ошибки провайдера передаются.

## Пример

```c
FVM_GraphicsHandle vertex;
FVM_Result result = fvm_graphics_buffer_create_typed(device,
    FVM_GRAPHICS_BUFFER_VERTEX_F32, 3, 2, &vertex);
```

[Старые байтовые буферы](FVM_GRAPHICS_BUFFER_CREATE.ru.md) · [Разметка](FVM_GRAPHICS_BUFFER_INFO.ru.md) · [Загрузка элементов](FVM_GRAPHICS_BUFFER_UPLOAD_ELEMENTS.ru.md) · [Реализация](../src/capi/graphics_buffer_typed.c).

С 0.2776 прежняя функция задаёт STATIC_DRAW через [функцию с подсказкой](FVM_GRAPHICS_BUFFER_CREATE_TYPED_USAGE.ru.md). Гостевой API: [Подсказка bufferUsage](AVM2_CONTEXT3D_BUFFER_USAGE.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_buffer_create_typed` | function | [include/flashvm/graphics_buffer.h:56](../include/flashvm/graphics_buffer.h#L56) |
| `fvm_graphics_buffer_dispose` | function | [include/flashvm/graphics_device.h:160](../include/flashvm/graphics_device.h#L160) |
| `FVM_GRAPHICS_BUFFER_INDEX_U16` | enum constant | [include/flashvm/graphics_buffer.h:22](../include/flashvm/graphics_buffer.h#L22) |
| `FVM_GRAPHICS_BUFFER_VERTEX_F32` | enum constant | [include/flashvm/graphics_buffer.h:21](../include/flashvm/graphics_buffer.h#L21) |
| `FVM_GRAPHICS_DEVICE_MAX_BYTES` | macro / define | [include/flashvm/graphics_device.h:15](../include/flashvm/graphics_device.h#L15) |
| `FVM_GraphicsBufferKind` | enum | [include/flashvm/graphics_buffer.h:18](../include/flashvm/graphics_buffer.h#L18) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
