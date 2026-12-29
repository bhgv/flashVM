# fvm_graphics_device_copy_render_target

[English](FVM_GRAPHICS_DEVICE_COPY_RENDER_TARGET.md) · [Нативная область](GRAPHICS_RENDER_TARGET.ru.md) · [Захват AS3](AVM2_CONTEXT3D_DRAW_TO_BITMAP_DATA.ru.md)

```c
#include <flashvm/graphics_target.h>
FVM_Result fvm_graphics_device_copy_render_target(FVM_GraphicsDevice *device,
    void *rgba, unsigned int width, unsigned int height, size_t stride,
    size_t capacity, int opaque);
```

Библиотека: flashvm. Заимствует настроенное эталонное устройство в потоке владельца. Заимствует записываемую память `rgba` на время вызова; передачи владения нет. `width` и `height` — положительные размеры назначения в пикселях до 4096; `stride` — байты строки, минимум width × 4; `capacity` включает последнюю полную строку, (height − 1) × stride + width × 4. Арифметика проверяется до callback. `opaque` равен 0 для straight RGBA8 или 1 для установки alpha 255 в копируемой области.

Копирует активный цвет back или грань 2D/cube, mip 0. Ограничивает копию общей областью слева сверху; без масштабирования и преобразования в premultiplied. Прочие байты и padding строк сохраняются. Один ограниченный закрытый снимок защищает назначение даже при частичном отказе чтения провайдера. Не выводит, не очищает, не меняет pipeline, D24S8, выбор цели, размеры и счётчики. Не выдаёт указатель провайдера. Чтение синхронное, без повторного входа в гостя.

[`FVM_OK`](../include/flashvm/flashvm.h#L44) — вся копия успешна; [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) — null, неверные размеры, stride/capacity или opaque; [`FVM_ERROR`](../include/flashvm/flashvm.h#L45) — потеря или отсутствие настройки; [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) — нет эталонных callback чтения; [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) — отказ выделения снимка. Другие ошибки провайдера передаются без изменения назначения.

[Исходник теста](../tests/graphics_render_target.c) проверяет ограниченную копию, alpha, padding, неверную capacity и изоляцию опубликованного front. [Размер активной цели](FVM_GRAPHICS_DEVICE_RENDER_SIZE.ru.md) нужен для выделения памяти, [readback front](FVM_GRAPHICS_DEVICE_READBACK.ru.md) — для уже показанного изображения. [Реализация](../src/capi/graphics_target_copy.c).

[RGBA16F, 0.2826](GRAPHICS_AGAL2.ru.md#half-scope-02826) — очистка half на CPU нормирует байты, снимок с насыщением до RGBA8. Размеры точного чтения half и D24S8 независимы.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_graphics_device_copy_render_target` | function | [include/flashvm/graphics_target.h:70](../include/flashvm/graphics_target.h#L70) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:78](../src/capi/graphics_device_internal.h#L78) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
