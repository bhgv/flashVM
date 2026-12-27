# fvm_pbj_filter_texture_set_sample

[English](FVM_PBJ_FILTER_TEXTURE_SET_SAMPLE.md) · [Инициализация таблицы](FVM_PBJ_FILTER_TEXTURE_SET_INIT.ru.md) · [Туториал](../examples/embedding/pbj_filter_textures/README.ru.md)

## Назначение и объявление

Использовать допущенный набор независимых дополнительных текстур как
callback `FVM_PbjFilterRender.extra`. Таблица выбирает явный индекс
формата PBJ; общий C-семплер выполняет ближайшую или линейную выборку
с границей ZERO.

Заголовок: `flashvm/pbj_filter_textures.h`, ядро FlashVM C90.

```c
FVM_Result fvm_pbj_filter_texture_set_sample(
    void *opaque, unsigned int index, FVM_PbjTextureFilter filter,
    float x, float y, float *result, size_t count);
```

| Параметр | Значение |
|---|---|
| opaque | Ненулевой указатель на живой инициализированный [FVM_PbjFilterTextureSet](../include/flashvm/pbj_filter_textures.h#L26). |
| index | Индекс формата 0..255. Основной отсутствует: его предоставляет рендерер. |
| filter | [FVM_PBJ_TEXTURE_NEAREST](../include/flashvm/pbj_texture.h#L16) или [FVM_PBJ_TEXTURE_LINEAR](../include/flashvm/pbj_texture.h#L17). |
| x, y | Конечные пиксельные координаты. Центр первого пикселя (0.5, 0.5). |
| result | Записываемый массив count float-ячеек; неизменен при отказе. |
| count | Точное число каналов 1..4 выбранного представления. |

Для центра вне текстуры вернуть все нули; для допустимого центра общий
семплер ограничивает линейные отсчёты краем. [`FVM_OK`](../include/flashvm/flashvm.h#L44) — завершённая
выборка, [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49) — отсутствующий индекс; [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) —
нулевая таблица, индекс вне диапазона, неверная форма, количество,
координаты или режим. [`FVM_ERROR`](../include/flashvm/flashvm.h#L45) — неконечная прочитанная ячейка.
См. [общий семплер текстур](PBJ_TEXTURE.ru.md).

Без передачи владения, выделения памяти, вызова скрипта или блокировок.
Таблица, заимствованные виды и пиксели остаются неизменными до возврата.
Параллельные читатели могут разделять их с отдельными выходными массивами.

## Пример

```c
request.extra = fvm_pbj_filter_texture_set_sample;
request.extra_opaque = &set;
```

Здесь request — инициализированный [FVM_PbjFilterRender](../include/flashvm/pbj_filter_render.h#L18), set допущен
через [fvm_pbj_filter_texture_set_init](FVM_PBJ_FILTER_TEXTURE_SET_INIT.ru.md).
[Нативный фильтр](FVM_PBJ_FILTER_RENDER_RGBA8.ru.md) вызывает callback лишь
для неосновных индексов. [Пример C](../examples/embedding/pbj_filter_textures/main.c),
[реализация](../src/capi/pbj_filter_textures.c) и
[регрессия](../tests/pbj_filter_textures.c).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `fvm_pbj_filter_texture_set_init` | function | [include/flashvm/pbj_filter_textures.h:42](../include/flashvm/pbj_filter_textures.h#L42) |
| `fvm_pbj_filter_texture_set_sample` | function | [include/flashvm/pbj_filter_textures.h:59](../include/flashvm/pbj_filter_textures.h#L59) |
| `FVM_PBJ_TEXTURE_LINEAR` | enum constant | [include/flashvm/pbj_texture.h:17](../include/flashvm/pbj_texture.h#L17) |
| `FVM_PBJ_TEXTURE_NEAREST` | enum constant | [include/flashvm/pbj_texture.h:16](../include/flashvm/pbj_texture.h#L16) |
| `FVM_PbjFilterRender` | struct | [include/flashvm/pbj_filter_render.h:18](../include/flashvm/pbj_filter_render.h#L18) |
| `FVM_PbjFilterTextureSet` | struct | [include/flashvm/pbj_filter_textures.h:26](../include/flashvm/pbj_filter_textures.h#L26) |
| `FVM_PbjTextureFilter` | enum | [include/flashvm/pbj_texture.h:15](../include/flashvm/pbj_texture.h#L15) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
