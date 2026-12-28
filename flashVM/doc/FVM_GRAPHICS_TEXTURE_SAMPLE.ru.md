# fvm_graphics_texture_sample

[English](FVM_GRAPHICS_TEXTURE_SAMPLE.md) · [Хранилище текстур](GRAPHICS_TEXTURE.ru.md) · [Туториал](../examples/embedding/graphics_textures/README.ru.md)

## Назначение

Прочитать нормированный RGBA из существующей текстуры провайдера без GPU,
окна и состояния шейдера. Это детерминированная эталонная выборка с явным
уровнем для будущих инструкций текстур в AGAL.

## Синтаксис

```c
#include "flashvm/graphics_sampler.h"

FVM_Result fvm_graphics_texture_sample(FVM_GraphicsDevice *device,
    FVM_GraphicsHandle texture, unsigned int face, unsigned int level,
    double u, double v, FVM_GraphicsTextureWrap wrap_u,
    FVM_GraphicsTextureWrap wrap_v, FVM_GraphicsTextureFilter filter,
    double out_rgba[4]);
```

Линковать библиотеку FlashVM. Дополнительные библиотеки или новая версия ABI
провайдера не нужны.

| Параметр | Значение |
| --- | --- |
| device | Существующее устройство потока владельца. Заимствуется на вызов. |
| texture | Живой токен текстуры этого устройства; обычные, вершинные и индексные буферы недопустимы. |
| face | Грань от нуля: 0 у 2D, 0–5 у куба. Явная грань, не пространственное направление. |
| level | Существующий mip от нуля, 0 — базовый уровень. Без автоматической генерации/выбора mip. |
| u, v | Конечные нормированные координаты вправо/вниз. Центр текселя (i,j) — ((i+0.5)/ширина,(j+0.5)/высота). |
| wrap_u, wrap_v | Независимая адресация: [FVM_GRAPHICS_TEXTURE_CLAMP](../include/flashvm/graphics_sampler.h#L28) продлевает край, [FVM_GRAPHICS_TEXTURE_REPEAT](../include/flashvm/graphics_sampler.h#L29) повторяет с периодом 1. |
| filter | [FVM_GRAPHICS_TEXTURE_NEAREST](../include/flashvm/graphics_sampler.h#L19) выбирает один тексель, [FVM_GRAPHICS_TEXTURE_LINEAR](../include/flashvm/graphics_sampler.h#L20) интерполирует четыре соседних текселя (билинейно). |
| out_rgba | Память вызывающего для четырёх double R,G,B,A в [0,1], прямая альфа, без преобразования sRGB. |

## Результат и выполнение

[FVM_OK](../include/flashvm/flashvm.h#L44) означает запись всех четырёх каналов. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) — null,
неверная/чужая/истёкшая текстура, неправильная грань или уровень, бесконечные
координаты/NaN, неизвестное перечисление. [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) — у провайдера
нет расширения чтения байтов геометрии. Любой отказ чтения передаётся
вызывающему. При ошибке все четыре значения выхода неизменны. Функция
не выделяет постоянную память, не меняет байты, состояние или бюджеты.
Выполняет одно либо четыре синхронных чтения по четыре байта; вызывать только
в потоке владельца устройства, без повторного входа в VM/устройство.
CPU-провайдер работает даже без настроенной поверхности. Аппаратный
провайдер с чтением может поддерживать эталонный путь, но чтение каждого
текселя не является аппаратно ускоренной отрисовкой.

## Правило выборки и пример

Clamp ограничивает координаты [0,1], repeat оставляет дробную часть.
Nearest выбирает floor(u*ширина) с поправкой на край. Для linear:
x=u*ширина-0.5, y=v*высота-0.5; floor(x/y) определяет первые тексели, дробные
части — веса. Оба соседних индекса адресуются независимо, включая шов repeat.
Каналы интерполируются отдельно в байтовой шкале и делятся на 255.
Уровень 1x1 всегда возвращает один пиксель, в том числе с linear/repeat.

```c
double rgba[4];
/* texture — живой токен, загруженный через fvm_graphics_texture_upload. */
FVM_Result result = fvm_graphics_texture_sample(device, texture, 0, 0,
    0.5, 0.5, FVM_GRAPHICS_TEXTURE_CLAMP, FVM_GRAPHICS_TEXTURE_CLAMP,
    FVM_GRAPHICS_TEXTURE_LINEAR, rgba);
```

У текстуры 2x2 эта позиция усредняет четыре текселя. Запускаемый туториал
загружает один mip грани куба 5 и читает известные значения RGBA.
Преобразование направления куба, трилинейная/анизотропная фильтрация,
сжатый ATF, инструкция AGAL tex и GPU-привязка ещё не реализованы.

См. [create](FVM_GRAPHICS_TEXTURE_CREATE.ru.md),
[upload](FVM_GRAPHICS_TEXTURE_UPLOAD.ru.md), [level](FVM_GRAPHICS_TEXTURE_LEVEL.ru.md)
и [dispose](FVM_GRAPHICS_TEXTURE_DISPOSE.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_GRAPHICS_TEXTURE_CLAMP` | enum constant | [include/flashvm/graphics_sampler.h:28](../include/flashvm/graphics_sampler.h#L28) |
| `FVM_GRAPHICS_TEXTURE_LINEAR` | enum constant | [include/flashvm/graphics_sampler.h:20](../include/flashvm/graphics_sampler.h#L20) |
| `FVM_GRAPHICS_TEXTURE_NEAREST` | enum constant | [include/flashvm/graphics_sampler.h:19](../include/flashvm/graphics_sampler.h#L19) |
| `FVM_GRAPHICS_TEXTURE_REPEAT` | enum constant | [include/flashvm/graphics_sampler.h:29](../include/flashvm/graphics_sampler.h#L29) |
| `fvm_graphics_texture_sample` | function | [include/flashvm/graphics_sampler.h:47](../include/flashvm/graphics_sampler.h#L47) |
| `fvm_graphics_texture_upload` | function | [include/flashvm/graphics_texture.h:82](../include/flashvm/graphics_texture.h#L82) |
| `FVM_GraphicsDevice` | struct | [src/capi/graphics_device_internal.h:39](../src/capi/graphics_device_internal.h#L39) |
| `FVM_GraphicsHandle` | struct | [include/flashvm/graphics_device.h:23](../include/flashvm/graphics_device.h#L23) |
| `FVM_GraphicsTextureFilter` | enum | [include/flashvm/graphics_sampler.h:17](../include/flashvm/graphics_sampler.h#L17) |
| `FVM_GraphicsTextureWrap` | enum | [include/flashvm/graphics_sampler.h:26](../include/flashvm/graphics_sampler.h#L26) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
