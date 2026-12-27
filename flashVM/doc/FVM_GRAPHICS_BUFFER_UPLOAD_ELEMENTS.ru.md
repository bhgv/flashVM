# fvm_graphics_buffer_upload_elements

[English](FVM_GRAPHICS_BUFFER_UPLOAD_ELEMENTS.md) · [Графическое устройство](GRAPHICS_DEVICE.ru.md) · [Учебный пример](../examples/embedding/graphics_buffers/README.ru.md)

Скопировать целые вершины либо индексы в ограниченный диапазон типизированного буфера.

## Синтаксис

```c
#include <flashvm/graphics_buffer.h>
FVM_Result fvm_graphics_buffer_upload_elements(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle handle, size_t start, size_t count, const void *data, size_t bytes);
```

Библиотека: flashvm.

## Параметры, владение и ограничения

- device: заимствованное живое устройство владельца.
- handle: живой типизированный буфер этого устройства. Прежние RAW отклоняются.
- start: индекс элемента назначения; равен длине буфера только для пустого диапазона.
- count: число полных вершин либо индексов, не больше остатка назначения.
- data: заимствованные плотные little-endian байты (IEEE binary32 или uint16) с нулевого исходного элемента. Null допустим только при нуле байтов.
- bytes: строго count*stride, не вместимость. Вся проверка до callback провайдера. Провайдер копирует до возврата; затем исходную память можно менять или освобождать.

Только поток владельца; не входить повторно из callback провайдера. Нативный API независим от профиля SWF; привязка типизированных буферов AS3 в этой серии ещё не реализована.

## Результаты

[FVM_OK](../include/flashvm/flashvm.h#L44) после успешной копии (включая пустой диапазон). [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) для чужих/удалённых/RAW-токенов, потери устройства, ошибок диапазона, размера или null непустого источника. Отказ провайдера сохраняет прежние байты по старому ABI. Координаты, индексы и данные шейдера здесь не интерпретируются.

## Пример

```c
const unsigned char xy[8] = {0, 0, 128, 63, 0, 0, 0, 192};
FVM_Result result = fvm_graphics_buffer_upload_elements(device,
    vertex, 1, 1, xy, sizeof(xy));
```

[Старые байтовые буферы](FVM_GRAPHICS_BUFFER_CREATE.ru.md) · [Разметка](FVM_GRAPHICS_BUFFER_INFO.ru.md) · [Загрузка элементов](FVM_GRAPHICS_BUFFER_UPLOAD_ELEMENTS.ru.md) · [Реализация](../src/capi/graphics_buffer_typed.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_buffer_upload_elements` | function | [include/flashvm/graphics_buffer.h:69](../include/flashvm/graphics_buffer.h#L69) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:38](../src/capi/graphics_device_internal.h#L38) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
