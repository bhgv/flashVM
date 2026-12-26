# Компоновка однородного GroupElement (SWF 10)

[English](AVM2_FTE_GROUP_LAYOUT.md) · [GroupElement](AVM2_SWF10_GROUP_ELEMENT.ru.md) · [Компоновка](AVM2_FTE_LINE_LAYOUT.ru.md) · [Навигация](AVM2_FTE_BOUNDARY.ru.md)

Используйте GroupElement для редактирования абзаца как дерева вместо преобразования модели приложения в плоскую строку. Вложенная группа и текстовые записи остаются настоящими управляемыми объектами с исходными родителями и связями TextBlock. Нативный компоновщик временно объединяет только **логический текст** после проверки профиля. Он формирует единую последовательность общим заблокированным ElementFormat, поэтому комбинируемый знак из другого листа может входить в тот же атом. Переносы и границы слов Unicode используют всю последовательность. Изменение потомка инвалидирует блок через существующие связи владения.

[Разные шрифты и размеры](AVM2_FTE_MIXED_FACES.ru.md) расширяют исходный однородный профиль при совпадении локали и флагов шейпинга; [разные краски](AVM2_FTE_MIXED_PAINT.ru.md) также поддержаны.

## Поддержка и исключения

Допускаются вложенные группы, пустые текстовые листья, штатный горизонтальный/автоматический поворот, без собственного формата группы, зеркального диспетчера и GraphicElement. Для однородного случая непустые листья могут ссылаться на один ElementFormat. Расширенный многошрифтовой профиль проверяет фактические селекторы и общие параметры, не подставляя шрифт первого листа. Общий стиль должен удовлетворять [горизонтальному профилю](AVM2_FTE_LINE_LAYOUT.ru.md). До объединения ограничено 4096 посещаемых узлов и 16 384 байта UTF-8 суммарного ввода; компоновщик также проверяет предел 4096 скаляров. Пустая группа завершается без шрифта. Разные локали/флаги, графика, самостоятельное форматирование группы, негоризонтальный поворот, зеркала, сложный bidi и полная межэлементная компоновка остаются открытыми.

ActionScript продолжает использовать TextBlock.createTextLine, существующие запросы и API редактирования GroupElement. Новых публичных классов/членов Flash нет. Ошибка неподдержанной компоновки не меняет прежнюю цепочку строк. Ранее инвалидированные снимки остаются недействительными; восстановите допустимый формат и создайте новую строку.

## Внутренний вход C90

[fte_layout_source.h](../src/avm2/fte_layout_source.h):

`fvm_fte_layout_source(context, content, raw, leaf)`

- `context`: живой контекст; вызов только в потоке владельца.
- `content`: удерживаемый нативный TextElement или GroupElement данного контекста.
- `raw`: выходная ячейка вызывающего для полного логического текста UTF-16 в виде String VM с длиной либо null для TextElement с null.
- `leaf`: выходной указатель на заимствуемый представительный TextElement; null у пустого источника.

[FVM_OK](../include/flashvm/flashvm.h#L44) записывает оба выхода. Для TextElement строка заимствуется без создания новой; для группы проверяется содержимое и объединённая логическая строка принадлежит контексту. Удерживайте полученную строку до следующей управляемой операции, а content — пока нужен представительный лист. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) отклоняет несовместимые объекты или неверные связи, [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) — неподдержанный профиль/предел группы, [FVM_ERROR](../include/flashvm/flashvm.h#L45) и [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) — исчерпание работы и отказ выделения. Нет гостевых вызовов и изменений дерева. Существующие [fvm_fte_compose_line_atoms](../src/avm2/fte_atoms.h#L34), [fvm_fte_compose_line](../src/avm2/fte_line_layout.cpp#L347), [fvm_fte_line_at_char](../src/avm2/fte_line_chain.cpp#L349) и [fvm_fte_block_boundary](../src/avm2/fte_boundary.cpp#L187) используют один помощник источника: одинаковые позиции и граф в обоих режимах выполнения и C-вызовах.

## Пример

В [DeviceMetricsMovie](../examples/actionscript/swf10_font_metrics/README.ru.md) создайте вложенные группы с A и комбинируемым акутом в разных листьях и заключительной A в третьем листе; один формат общий. Три единицы UTF-16 образуют два атома; первый заканчивается индексом 2. Измените последний лист и проверьте инвалидизацию прежней строки, задайте другую локаль в клоне формата и убедитесь в отказе компоновки. Восстановите формат и скомпонуйте заново. Нативный тест проверяет независимую таблицу атомов после GC.

[Помощник источника](../src/avm2/fte_layout_source.cpp) · [Нативный компоновщик](../src/avm2/fte_line_layout.cpp) · [Цепочка строк](../src/avm2/fte_line_chain.cpp) · [C-регрессия](../tests/avm2_fte_line_checks.hpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_fte_block_boundary` | function | [src/avm2/fte_boundary.cpp:187](../src/avm2/fte_boundary.cpp#L187) |
| `fvm_fte_compose_line` | function | [src/avm2/fte_line_layout.cpp:347](../src/avm2/fte_line_layout.cpp#L347) |
| `fvm_fte_compose_line_atoms` | function | [src/avm2/fte_atoms.h:34](../src/avm2/fte_atoms.h#L34) |
| `fvm_fte_layout_source` | function | [src/avm2/fte_layout_source.cpp:206](../src/avm2/fte_layout_source.cpp#L206) |
| `fvm_fte_line_at_char` | function | [src/avm2/fte_line_chain.cpp:349](../src/avm2/fte_line_chain.cpp#L349) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
