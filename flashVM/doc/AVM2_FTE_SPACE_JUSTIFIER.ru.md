# SpaceJustifier: межсловное выравнивание

[English](AVM2_FTE_SPACE_JUSTIFIER.md) · [TextBlock](AVM2_SWF10_TEXT_BLOCK.ru.md) · [TextLine](AVM2_SWF10_TEXT_LINE.ru.md) · [Туториал](../examples/actionscript/swf10_space_justifier/README.ru.md)

TextBlock умеет компоновать текст слева направо, распределяя свободное
горизонтальное пространство между независимыми обычными глифами U+0020.
Это нативная раскладка FlashVM: интерпретатор и JIT вызывают один C-вход и
общий движок шейпинга и размещения, без приближения на ActionScript или второго
рендерера.

## Допустимый профиль

Установите `block.textJustifier = new SpaceJustifier("en", "allButLast", false)`.
Прежние правила копирования при присваивании и validity сохраняются.
Допустимые значения `lineJustification`:

| Режим | Действие |
|---|---|
| unjustified | Обычная раскладка и позиции без растяжения. |
| allButLast | Растянуть межсловные пробелы во всех непоследних строках блока, включая строку перед обязательным разрывом, за которым есть текст; последняя остаётся естественной ширины. |
| allIncludingLast | Растянуть и последнюю строку при наличии подходящих промежутков. |

Поддержаны точные шрифты и разные размеры/краски с общей политикой
шейпинга, горизонтальная латинская базовая линия, LTR уровня ноль, без
межбуквенного растяжения и табуляций. CRLF поглощает две единицы UTF-16;
обязательный разрыв в самом конце текста входит в последнюю строку. Слово без подходящих промежутков сохраняет естественную ширину;
слишком широкий неделимый кластер не сжимается. Начальные пробелы сохраняются,
концевые обычные пробелы при выравнивании остаются атомами нулевой ширины.
Естественная метрика измерена после учёта этого правила и до растяжения.
Это межсловная политика, не полный алгоритм Adobe. Межбуквенное растяжение, настраиваемые пределы, EastAsianJustifier,
профили смешанного шейпинга и сравнение с историческим Player ещё открыты.
Публичный нативный JUSTIFY сохраняет естественную ширину конца каждого
абзаца; только FTE allButLast использует конец целого TextBlock.

`TextLine.textWidth` выдаёт фактическую логическую ширину в пикселях,
`unjustifiedTextWidth` — естественную ширину той же сформированной строки,
не границы закрашенных пикселей. Таблица атомов и контуры используют
фактические позиции, поэтому поиск и рисование согласованы. Контуры глифов
не масштабируются.

## Нативные вызовы

- [fvm_fte_compose_line_justified](FVM_FTE_COMPOSE_LINE_JUSTIFIED.ru.md):
  внутренний C90-вход для того же TextElement и собственных снимков.
- [fvm_text_layout_line_unjustified_advance](FVM_TEXT_LAYOUT_LINE_UNJUSTIFIED_ADVANCE.ru.md):
  публичный запрос к неизменяемой раскладке.
- [Выравнивание раскладки](TEXT_JUSTIFY.ru.md): общий нативный алгоритм,
  применяемый и вне FTE.

Название и поведение API: [AIR SDK TextLine](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/TextLine.html)
и [AIR SDK управление текстом](https://airsdk.dev/docs/development/text/using-the-flash-text-engine/controlling-text).

[Справочник LineJustification AIR SDK](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/LineJustification.html). Сравнение исторической версии Player ещё необходимо.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_fte_compose_line_justified` | function | [src/avm2/fte_atoms.h:113](../src/avm2/fte_atoms.h#L113) |
| `fvm_text_layout_line_unjustified_advance` | function | [include/flashvm/text_layout.h:200](../include/flashvm/text_layout.h#L200) |
<!-- source-links:end -->
