# fvm_pbj_rgba8_texture

[English](FVM_PBJ_RGBA8_TEXTURE.md) · [Выборка PBJ](PBJ_GRID.ru.md) · [Учебный пример](../examples/embedding/pbj_rgba/README.ru.md)

## Назначение

Скопировать принадлежащее хосту изображение прямого RGBA8 в нормированные
float-ячейки текстуры для выборки PBJ на CPU. Растровый поток может снять
буфер с заполнением между строками без создания AVM2 BitmapData. После
вызова входные байты не заимствуются. RGB сохраняется даже при нулевой альфе;
предумножение и преобразование цветового пространства не выполняются.

## Синтаксис

Подключить [flashvm/pbj_rgba.h](../include/flashvm/pbj_rgba.h) и связать
программу с реализацией преобразования PBJ на C либо библиотекой FlashVM.

```c
FVM_Result fvm_pbj_rgba8_texture(
    const unsigned char *rgba, size_t rgba_count,
    size_t width, size_t height, size_t stride,
    unsigned int channels, float *cells, size_t cell_count);
```

| Параметр | Назначение |
| --- | --- |
| rgba | Доступные только для чтения байты RGBA8 с нулевой строки. Не NULL. |
| rgba_count | Доступное число байтов, не менее (height - 1) × stride + width × 4. |
| width, height | Положительные размеры в пикселях. |
| stride | Шаг начала строк в байтах, не менее width × 4. |
| channels | Целое 1–4, первые каналы в порядке RGBA (R, RG, RGB, RGBA). |
| cells | Доступный для записи упакованный массив float, не NULL. |
| cell_count | Ровно width × height × channels, с представимым размером в байтах. |

Нет параметров по умолчанию или необязательных параметров. Заполнение
строк, в том числе необязательное заполнение последней строки, не читается.
Каждый выбранный байт преобразуется в float делением на 255.

## Результат и время жизни

- [`FVM_OK`](../include/flashvm/flashvm.h#L44): все ячейки записаны в порядке строк.
- [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47): неверный указатель, размер, шаг, ёмкость, число
  каналов или переполнение; ни одна выходная ячейка не меняется.

Нет выделений, обратных вызовов, блокирующих операций или удерживаемых
ссылок. Буферы не должны пересекаться. Вызывающий предотвращает параллельную
запись и обеспечивает действительную память заявленной ёмкости. Для
отмены и ограничений памяти допускайте каждую строку или тайл до вызова:
функция не обращается к бюджету VM. Доступна из C90 и C++98 независимо
от графического бэкенда, AVM2, интерпретатора или JIT.

## Пример и связанные функции

[Исполняемый пример](../examples/embedding/pbj_rgba/main.c) берёт две строки
с заполнением и копирует оба пикселя RGBA:

```c
unsigned char input[12] = {255, 0, 0, 255, 99, 99, 99, 99, 0, 255, 0, 128};
float texels[8];
FVM_Result result = fvm_pbj_rgba8_texture(input, sizeof(input), 1, 2, 8,
    4, texels, 8);
```

Первый тексель красный с полной альфой, второй зелёный с альфой 128/255.
Вызывающий может построить представление текстуры над этими ячейками для
[fvm_pbj_texture_sample](FVM_PBJ_TEXTURE_SAMPLE.ru.md). См.
[fvm_pbj_float_rgba8_region](FVM_PBJ_FLOAT_RGBA8_REGION.ru.md) для обратного
преобразования, [реализацию](../src/capi/pbj_rgba.c) и
[тесты](../tests/pbj_rgba.c). Сама функция ещё не применяет ShaderFilter к
списку отображения.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `fvm_pbj_float_rgba8_region` | function | [include/flashvm/pbj_rgba.h:61](../include/flashvm/pbj_rgba.h#L61) |
| `fvm_pbj_rgba8_texture` | function | [include/flashvm/pbj_rgba.h:45](../include/flashvm/pbj_rgba.h#L45) |
| `fvm_pbj_texture_sample` | function | [include/flashvm/pbj_texture.h:54](../include/flashvm/pbj_texture.h#L54) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
