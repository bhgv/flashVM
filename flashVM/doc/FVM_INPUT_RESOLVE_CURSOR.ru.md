# fvm_input_resolve_cursor — курсор отображения

[English](FVM_INPUT_RESOLVE_CURSOR.md) · [Общий API](AVM2_MOUSE_CURSOR.ru.md) · [Адаптер SDL](AVM2_CURSOR_SDL.ru.md)

Разрешает логический запрос курсора в заданной точке *текущей* сцены AVM2.
Например, хост может пересчитать форму после перемещения кнопки под
неподвижным указателем. Операция отделена от перемещения указателя и доставки
событий.

## Объявление

[`fvm_input_resolve_cursor`](../include/flashvm/mouse.h#L123) из
`flashvm/mouse.h`; требуется библиотека FlashVM.

```c
FVM_Result fvm_input_resolve_cursor(FVM_Context *context,
    double stage_x, double stage_y, FVM_CursorKind *out);
```

| Аргумент | Контракт |
| --- | --- |
| context | Заимствованный живой контекст в потоке владельца, вне teardown и GC |
| stage_x, stage_y | Конечные координаты в пикселях сцены, не в пикселях устройства и не в твипах; допустимы дробные значения и точки вне авторского прямоугольника |
| out | Обязательная память вызывающего для значения enum; при ошибке не меняется |

## Результат и владение

[`FVM_OK`](../include/flashvm/flashvm.h#L44) записывает одно значение enum. Явные запросы ARROW, HAND, BUTTON,
IBEAM или CUSTOM возвращаются без изменения; AUTO разрешается по общей
передней цели ввода (с учётом масок, видимости, mouseEnabled и mouseChildren).
Выделяемый или редактируемый TextField запрашивает IBEAM. SimpleButton либо
ближайший предок Sprite с buttonMode запрашивает HAND при истинном
useHandCursor, иначе ARROW. Обычная цель или промах на активной Stage даёт
ARROW. До появления Stage AVM2 возвращается AUTO; адаптер может восстановить
исходную форму хоста. Автоматический выбор старых кнопок AVM1 не добавлен.

[`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) означает некорректный контекст, координаты или
выходной указатель. Ограниченный обход сцены может вернуть [`FVM_ERROR`](../include/flashvm/flashvm.h#L45)
(бюджет/отмена), [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) (временная память) либо другую ошибку
сцены. При ошибке результат не публикуется. Обход заимствует сцену в потоке
владельца и удерживает необходимые объекты; вызывающему не передаются
управляемые указатели или ресурсы. Stage не создаётся, событие мыши не
доставляется, позиция указателя, логический запрос, видимость и декларации
возможностей не меняются. Запрос может выделять память и не имеет
гарантированного постоянного времени выполнения.

## Применение

```c
FVM_CursorKind shape;
FVM_Result result = fvm_input_resolve_cursor(context, stage_x, stage_y, &shape);
if (result == FVM_OK)
{
    /* Сопоставить shape с формой курсора SDK нативного окна. */
}
```

См. [учебный пример из исходников и тест](../examples/actionscript/swf10_mouse_cursor/README.ru.md)
и [реализацию](../src/capi/input_cursor_resolve.cpp).
SDL использует последние опубликованные хостом координаты; прочие адаптеры
могут передать заново преобразованные координаты после resize.
Исторический приоритет в смешанных фильмах, AVM1 и физические устройства
требуют отдельной проверки. API не создаёт курсор ОС.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `FVM_CursorKind` | enum | [include/flashvm/mouse.h:84](../include/flashvm/mouse.h#L84) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_input_resolve_cursor` | function | [include/flashvm/mouse.h:123](../include/flashvm/mouse.h#L123) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
