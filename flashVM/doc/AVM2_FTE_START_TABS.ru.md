# Позиции табуляции START в FTE (SWF 10)

[English](AVM2_FTE_START_TABS.md) · [TextBlock](AVM2_SWF10_TEXT_BLOCK.ru.md) · [Компоновка](AVM2_FTE_LINE_LAYOUT.ru.md) · [Атомы](AVM2_FTE_ATOMS.ru.md)

Настройка табуляции TextBlock теперь используется нативным компоновщиком. Для горизонтальных строк LTR явные позиции START задают пиксельные смещения от начала строки. Следующая позиция должна лежать строго впереди текущего пера. Если явных позиций больше нет, FlashVM продолжает с шагом 36 px от последней явной позиции или нуля при отсутствии таблицы. Табуляция добавляет логическое продвижение и атом без краски; видимый подставной глиф не создаётся. Пробные переносы и итоговый шейпинг общие для интерпретатора и нативного JIT.

В [справочнике TextBlock AIR SDK](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/TextBlock.html#tabStops) для остатка после явной таблицы указан стандартный интервал полдюйма; точное начало продолжения пока не сверено с историческим Flash Player. Другие выравнивания (center, end, decimal) и ненулевой lineOffset явно не поддержаны, приближения не выдаются за реализацию.

## Настройка и пределы

Назначьте Vector.<TabStop> объекту TextBlock. Блок владеет глубокой копией; правка исходного вектора и записей не влияет на него. Назначение нового вектора инвалидирует существующие строки. В допущенном профиле все выравнивания start, позиции конечны, строго возрастают в [0,1000000] px, не более 64. Null и пустой вектор используют обычную сетку 36 px. Допустимая позиция 0 пропускается, если перо уже в нуле. Неподдержанные выравнивание или размер приводят к отказу без публикации новой строки. Остальной [профиль компоновки FTE](AVM2_FTE_LINE_LAYOUT.ru.md) сохраняется.

Существующие публичные нативные API конечной и периодической раскладки сохраняют раздельную семантику. Только внутренний комбинированный вход поддерживает явные позиции с последующим повторением; арифметика общая для пробных переносов и итогового шейпинга.

## Внутренний вход C90

Заголовок: [fte_atoms.h](../src/avm2/fte_atoms.h).

`fvm_fte_compose_line_start_tabs(context, movie, element, start, width, fit, stops, count, out, atoms)`

- `context`, `movie`, `element`, `start`, `width`, `fit`: те же удерживаемые аргументы потока владельца, смещение UTF-16, ширина и политика fit, что у [fvm_fte_compose_line](AVM2_FTE_LINE_LAYOUT.ru.md).
- `stops`: заимствованный массив строго возрастающих конечных позиций в пикселях; null разрешён только при нулевом размере. `count`: от 0 до 64. Массив нужен только на время вызова; заимствование не выходит за его пределы.
- `out`: свободная память независимого снимка строки. `atoms`: указатель свободной выходной памяти дескриптора независимой таблицы атомов.

[FVM_OK](../include/flashvm/flashvm.h#L44) публикует оба выхода по существующим результатам success/complete/insufficientWidth. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) отклоняет неправильный массив или дескрипторы до компоновки; прочие ошибки шейпинга, работы и ресурсов соответствуют базовому API, оба выхода неизменны. Освобождайте строку через [`fvm_fte_line_layout_dispose`](../src/avm2/fte_line_layout.h#L101), таблицу через [`fvm_fte_atom_table_destroy`](../src/avm2/fte_atoms.h#L58). Без гостевых вызовов и изменений графа содержимого.

## Пример и проверки

В [DeviceMetricsMovie](../examples/actionscript/swf10_font_metrics/README.ru.md) используйте шрифт 20 px с продвижением A 12 px и последовательность A-tab-A-tab-A-tab-A. Позиции 20 и 50 размещают следующие буквы в 20, 50 и 86; общая ширина 98 px. Правка исходного вектора после конструктора не влияет на строку. Назначьте CENTER и проверьте, что компоновка отклоняется без замены инвалидированного снимка. C-хост отдельно проверяет синтетический атом табуляции (продвижение 8 px), неизменность выходов неверной сетки и семь арифметических случаев, включая конечную/периодическую сетки и предел размера.

[Адаптер настройки](../src/avm2/fte_tabs.cpp) · [Арифметика](../src/capi/text_layout_tab_grid.hpp) · [Шейпинг](../src/capi/text_layout_shape.inc) · [C-регрессия](../tests/avm2_fte_tab_checks.hpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_fte_atom_table_destroy` | function | [src/avm2/fte_atoms.h:58](../src/avm2/fte_atoms.h#L58) |
| `fvm_fte_compose_line` | function | [src/avm2/fte_line_layout.cpp:359](../src/avm2/fte_line_layout.cpp#L359) |
| `fvm_fte_compose_line_start_tabs` | function | [src/avm2/fte_atoms.h:48](../src/avm2/fte_atoms.h#L48) |
| `fvm_fte_line_layout_dispose` | function | [src/avm2/fte_line_layout.h:101](../src/avm2/fte_line_layout.h#L101) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
<!-- source-links:end -->
