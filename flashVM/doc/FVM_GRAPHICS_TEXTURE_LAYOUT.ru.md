# fvm_graphics_texture_layout

[English](FVM_GRAPHICS_TEXTURE_LAYOUT.md) · [Хранилище текстур](GRAPHICS_TEXTURE.ru.md) ·
[Создание](FVM_GRAPHICS_TEXTURE_CREATE.ru.md)

## Синтаксис

```c
#include <flashvm/graphics_texture.h>
FVM_Result fvm_graphics_texture_layout(unsigned int width, unsigned int height,
    unsigned int faces, unsigned int levels, FVM_GraphicsTextureInfo *out);
```

Библиотека: FlashVM. Функция вычисляет точный логический размер хранилища,
нужного create, без выделений, вызовов провайдера и создания контекста.
Используйте её для проверки бюджета памяти и работы перед созданием ресурса.

| Параметр | Назначение |
| --- | --- |
| width, height | Размеры в пикселях, положительные степени двойки не более 2048. |
| faces | [FVM_GRAPHICS_TEXTURE_2D](../include/flashvm/graphics_texture.h#L14) (1) или [FVM_GRAPHICS_TEXTURE_CUBE](../include/flashvm/graphics_texture.h#L15) (6); куб квадратный. |
| levels | 0 — полная mip-цепочка до 1×1; иначе положительная длина её начала, включая уровень 0. |
| out | Изменяемая [FVM_GraphicsTextureInfo](../include/flashvm/graphics_texture.h#L20) вызывающего; struct_size = sizeof(*out). |

Возвращает [FVM_OK](../include/flashvm/flashvm.h#L44) с размерами, фактическим числом уровней, общим числом
байтов одной грани и суммарным размером всех граней. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47)
при null, неверном размере структуры, размерах/гранях/уровнях текстуры
или превышении логического предела байтов. Весь out неизменен при отказе.
Без синхронизации, выделения, устройства и блокирования. Допускается вызов
из любого потока со своим выходом. Успех не резервирует память и не
гарантирует успешное создание в бюджете устройства.

```c
FVM_GraphicsTextureInfo info;
info.struct_size = sizeof(info);
if (fvm_graphics_texture_layout(4, 2, FVM_GRAPHICS_TEXTURE_2D, 0, &info) == FVM_OK) {
    /* info.levels == 3; info.bytes == 44 */
}
```

См. [независимый тест разметки](../tests/graphics_texture_fixture.inc) и
[реализацию](../src/capi/graphics_texture.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_GRAPHICS_TEXTURE_2D` | macro / define | [include/flashvm/graphics_texture.h:14](../include/flashvm/graphics_texture.h#L14) |
| `FVM_GRAPHICS_TEXTURE_CUBE` | macro / define | [include/flashvm/graphics_texture.h:15](../include/flashvm/graphics_texture.h#L15) |
| `fvm_graphics_texture_layout` | function | [include/flashvm/graphics_texture.h:107](../include/flashvm/graphics_texture.h#L107) |
| `FVM_GraphicsTextureInfo` | struct | [include/flashvm/graphics_texture.h:20](../include/flashvm/graphics_texture.h#L20) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
