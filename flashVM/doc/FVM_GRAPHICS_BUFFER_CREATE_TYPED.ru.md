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
- kind: FVM_GRAPHICS_BUFFER_VERTEX_F32 (плотный IEEE binary32) или FVM_GRAPHICS_BUFFER_INDEX_U16 (плотный unsigned 16-bit); RAW здесь не допускается.
- count: положительное число элементов (вершин либо индексов).
- components: 1..64 для вершин, строго один для индексов. Шаг соответственно components*4 или 2 байта.
- out: записываемый токен, при отказе не меняется. Устройство владеет выделением; для удаления применять существующую fvm_graphics_buffer_dispose.

Только поток владельца; не входить повторно из callback провайдера. Нативный API независим от профиля SWF; привязка типизированных буферов AS3 в этой серии ещё не реализована.

## Результаты

FVM_OK публикует типизированный токен. FVM_INVALID_ARGUMENT — ошибочные тип, число, указатели, разметка либо объём свыше FVM_GRAPHICS_DEVICE_MAX_BYTES. FVM_OUT_OF_MEMORY — бюджет/предел ресурсов или отказ выделения. FVM_ERROR возможен для потерянного устройства или отказа провайдера; прочие ошибки провайдера передаются.

## Пример

```c
FVM_GraphicsHandle vertex;
FVM_Result result = fvm_graphics_buffer_create_typed(device,
    FVM_GRAPHICS_BUFFER_VERTEX_F32, 3, 2, &vertex);
```

[Старые байтовые буферы](FVM_GRAPHICS_BUFFER_CREATE.ru.md) · [Разметка](FVM_GRAPHICS_BUFFER_INFO.ru.md) · [Загрузка элементов](FVM_GRAPHICS_BUFFER_UPLOAD_ELEMENTS.ru.md) · [Реализация](../src/capi/graphics_buffer_typed.c).
