# fvm_pbj_filter_texture_set_init

[English](FVM_PBJ_FILTER_TEXTURE_SET_INIT.md) · [Нативный фильтр PBJ](FVM_PBJ_FILTER_RENDER_RGBA8.ru.md) · [Туториал](../examples/embedding/pbj_filter_textures/README.ru.md)

## Назначение

Допустить полный набор вторичных текстур Pixel Bender один раз до исполнения
пиксельной сетки независимым рендерером. Основной RGBA-источник предоставляет
сам сервис фильтра. Компактная заимствованная таблица связывает каждый
остальной индекс формата с упакованным float-представлением, без объектов VM
и скрытого выделения памяти.

## Объявление

Заголовок: `flashvm/pbj_filter_textures.h`. Библиотека: ядро FlashVM, C90 / C++98.

```c
FVM_Result fvm_pbj_filter_texture_set_init(
    const FVM_PbjFloatPlan *plan, unsigned int primary,
    const FVM_PbjFilterTextureBinding *bindings, size_t count,
    FVM_PbjFilterTextureSet *out);
```

| Параметр | Значение |
|---|---|
| plan | Живой неизменяемый скомпилированный числовой план PBJ, не декодер. |
| primary | Индекс формата 0..255 объявленного четырёхканального источника, подставляемого нативным фильтром. |
| bindings | Заимствованный непрерывный массив дополнительных пар индекс/вид в любом порядке. NULL только при count=0. |
| count | Число дополнительных привязок, 0..255. Каждый объявленный неосновной индекс встречается ровно один раз. |
| out | Записываемая таблица без пересечения с входным массивом и буферами пикселей. Получает полную карту только при успехе. |

Представление каждой привязки содержит упакованные float-ячейки по строкам,
точное число ячеек, положительные ширину и высоту в пикселях не более
[`FVM_PBJ_TEXTURE_MAX_EXTENT`](../include/flashvm/pbj_texture.h#L13) и 1..4 канала согласно плану. Инициализатор
проверяет размеры и произведения, но не значения ячеек. Основной или
необъявленный индекс передавать нельзя. Конечность прочитанных ячеек
проверяет выборка.

## Результаты и время жизни

- [`FVM_OK`](../include/flashvm/flashvm.h#L44): полная таблица без основного индекса.
- [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47): отсутствующий указатель, неверный, повторный или
  необъявленный индекс, отсутствующая вторичная привязка или неверная форма.
- [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48): указанный основной источник не объявляет четыре канала.

При отказе out неизменен. При успехе он заимствует виды по указателям; массив
и буферы ячеек должны оставаться живыми и неизменными во время использования.
Инициализатор не выделяет память, не запускает ActionScript, не опрашивает
исполнение и не блокируется. Независимые инициализации допустимы с разными
выходами; параллельная выборка требует неизменяемой заимствованной памяти.

## Пример и смежные функции

[Пример C90](../examples/embedding/pbj_filter_textures/main.c) объявляет
RGBA основной индекс 7 и вторичный 2, инициализирует один вид и передаёт
[`fvm_pbj_filter_texture_set_sample`](../include/flashvm/pbj_filter_textures.h#L59) в `FVM_PbjFilterRender.extra`.
Сервис рендера использует карту без копии вторичных пикселей.
См. [справку выборки](FVM_PBJ_FILTER_TEXTURE_SET_SAMPLE.ru.md),
[выборку текстуры](PBJ_TEXTURE.ru.md), [реализацию](../src/capi/pbj_filter_textures.c)
и [регрессию](../tests/pbj_filter_textures.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `fvm_pbj_filter_texture_set_init` | function | [include/flashvm/pbj_filter_textures.h:42](../include/flashvm/pbj_filter_textures.h#L42) |
| `fvm_pbj_filter_texture_set_sample` | function | [include/flashvm/pbj_filter_textures.h:59](../include/flashvm/pbj_filter_textures.h#L59) |
| `FVM_PBJ_TEXTURE_MAX_EXTENT` | macro / define | [include/flashvm/pbj_texture.h:13](../include/flashvm/pbj_texture.h#L13) |
| `FVM_PbjFilterRender` | struct | [include/flashvm/pbj_filter_render.h:18](../include/flashvm/pbj_filter_render.h#L18) |
| `FVM_PbjFilterTextureBinding` | struct | [include/flashvm/pbj_filter_textures.h:18](../include/flashvm/pbj_filter_textures.h#L18) |
| `FVM_PbjFilterTextureSet` | struct | [include/flashvm/pbj_filter_textures.h:26](../include/flashvm/pbj_filter_textures.h#L26) |
| `FVM_PbjFloatPlan` | struct | [src/capi/pbj_float_private.h:116](../src/capi/pbj_float_private.h#L116) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
