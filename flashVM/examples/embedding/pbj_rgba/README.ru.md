# Преобразовать сетку PBJ в RGBA8

[English](README.md)

1. Изучите [fvm_pbj_float_rgba8](../../../doc/FVM_PBJ_FLOAT_RGBA8.ru.md).
2. Соберите примеры встраивания FlashVM и цель `flashvm_examples_embedding_pbj_rgba_main`.
3. Запустите цель. Она выведет два пикселя RGBA: `255 0 255 255` и `128 255 0 255`.
4. Изучите [main.c](main.c), измените нормированные каналы и режим прозрачности. Помощник не требует VM или графического бэкенда ОС.

См. [учебник C-сетки](../pbj_grid/README.ru.md), чтобы получать float-значения вычислением, а не константами.


## Вход со строковым шагом и отсечённый выход

Вторая часть снимает два пикселя прямого RGBA из изображения шириной в один
пиксель с шагом восемь байтов функцией [fvm_pbj_rgba8_texture](../../../doc/FVM_PBJ_RGBA8_TEXTURE.ru.md).
Затем она заполняет трёхстолбцовый двухстрочный растр значением 42,
со шагом 14 байтов. Область начинается в источнике (0,0), назначении (1,0),
размер 1 × 2. Вызвать [fvm_pbj_float_rgba8_region](../../../doc/FVM_PBJ_FLOAT_RGBA8_REGION.ru.md):
ячейки источника упакованы, назначение не обязано быть упакованным.
Вывести записанный пиксель и по одному соседнему байту и байту заполнения
каждой строки:

```text
255 0 0 255 | 42 42
0 255 0 128 | 42 42
```

Измените шаг источника либо прямоугольник цели на неверное значение.
Соответствующая функция вернёт [`FVM_INVALID_ARGUMENT`](../../../include/flashvm/flashvm.h#L47) без изменения цели;
программа завершится с кодом 2 или 3. Все буферы автоматические и не требуют
освобождения. Гостевой код или VM не нужны.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../../../include/flashvm/flashvm.h#L47) |
| `fvm_pbj_float_rgba8` | function | [include/flashvm/pbj_rgba.h:28](../../../include/flashvm/pbj_rgba.h#L28) |
| `fvm_pbj_float_rgba8_region` | function | [include/flashvm/pbj_rgba.h:61](../../../include/flashvm/pbj_rgba.h#L61) |
| `fvm_pbj_rgba8_texture` | function | [include/flashvm/pbj_rgba.h:45](../../../include/flashvm/pbj_rgba.h#L45) |
<!-- source-links:end -->
