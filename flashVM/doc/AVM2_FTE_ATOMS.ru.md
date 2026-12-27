# Логические атомы FTE, границы слов и статические строки

[English](AVM2_FTE_ATOMS.md) · [TextLine](AVM2_SWF10_TEXT_LINE.ru.md) · [TextBlock](AVM2_SWF10_TEXT_BLOCK.ru.md) · [Урок с зарегистрированным шрифтом](../examples/actionscript/swf10_font_metrics/README.ru.md)

Индекс символа не равен индексу глифа. Дополнительный скаляр занимает две единицы UTF-16, комбинация может содержать несколько глифов, а лигатура — представлять несколько символов. Компоновщик строки объединяет реальные упорядоченные интервалы кластеров HarfBuzz и сливает соседние кластеры, если они разрезают одну графему Unicode. Существующий классификатор libunibreak оценивает **полный исходный лист**, а не остаток после переноса, поэтому перенос внутри слова не придумывает границу слова. Табуляция имеет реальное логическое продвижение даже без нарисованного контура. Потреблённые жёсткие разделители вне сформированного диапазона не имеют атома.

Независимый результат C может владеть отдельной таблицей атомов и контуром. Адаптер TextLine копирует записи в закрытый фиксированный числовой Vector, отслеживаемый через управляемую запись строки. Шрифт и временная раскладка не удерживаются. Сцена использует то же нативное проецирование, что и другие объекты отображения; контуры строки не зависят от сохранения таблицы атомов.

## Справочник ActionScript (SWF 10)

Использовать строку из [TextBlock.createTextLine](AVM2_SWF10_TEXT_LINE.ru.md). Индексы атомов начинаются с нуля в строке, а индексы символов относятся к снимку всего блока. Все размеры ниже — допущенная горизонтальная логическая геометрия FlashVM в пикселях, а не рамки контуров глифов.

| Член | Результат |
|---|---|
| `atomCount:int` | Число сохранённых сформированных атомов только для чтения (включая логические табуляции и представленные пробелы). |
| `getAtomBounds(atomIndex:int):Rectangle` | Новый независимый локальный логический прямоугольник: x — начало пера кластера, y = −ascent, ширина — продвижение, высота ascent + descent. |
| `getAtomCenter(atomIndex:int):Number` | Середина логического продвижения вдоль базовой линии. |
| `getAtomTextBlockBeginIndex(atomIndex:int):int` | Включительное начало UTF-16 в блоке. |
| `getAtomTextBlockEndIndex(atomIndex:int):int` | Исключительный конец UTF-16 в блоке. |
| `getAtomIndexAtCharIndex(charIndex:int):int` | Соответствующий атом либо −1 для символа вне сохранённого сформированного диапазона (включая жёсткие переводы строки). |
| `getAtomIndexAtPoint(stageX:Number, stageY:Number):int` | Попадание точки сцены в логический прямоугольник с нативным обратным 2D/пространственным преобразованием. Полуоткрытые прямоугольники; нулевая ширина не попадает. Сингулярная проекция, неконечная точка и промах дают −1. |
| `getAtomBidiLevel(atomIndex:int):int` | Реальный разрешённый уровень вложенности кластера. |
| `getAtomTextRotation(atomIndex:int):String` | Определённый rotate0 в допущенном горизонтальном профиле. |
| `getAtomGraphic(atomIndex:int):DisplayObject` | Null в символьном профиле, отклоняющем GraphicElement. |
| `getAtomWordBoundaryOnLeft(atomIndex:int):Boolean` | Граница слова визуально слева: логическое начало при чётном уровне, логический конец при нечётном. Первый атом перенесённой LTR-строки не обязательно начинает слово. |

Неверные индексы атома вызывают RangeError. STATIC отклоняет запросы атомов и atomCount с Error. Обычные недействительные и пользовательски недействительные строки сохраняют прежние снимки атомов и контуров до замены или фиксации. Запрос старого снимка не означает соответствия отредактированному содержимому. Rectangle — новые объекты; изменение не меняет снимок. Зависимость от GTK или поиска системных шрифтов не добавлена.

## Validity и владение сцены

`validity:String` доступно для чтения и записи. Приложение может пометить действительную строку invalid или присвоить пользовательскую строку (до 16 384 байтов UTF-8 с длиной); пользовательскую метку можно заменить либо восстановить valid. Нативная правка заменяет метки связанных строк на invalid. Строку invalid нельзя восстановить присваиванием; создать новую. Приложение не может установить possiblyInvalid. Для продолжения компоновки нужен действительный префикс. Одна пользовательская метка меняет firstInvalidLine, но не инвалидирует последующие строки.

Присваивание static отсоединяет строку, очищает ссылки на блок/соседей, удаляет метаданные атомов и инвалидирует оставшийся хвост. Первоначальные нативные контуры, преобразование сцены, гостевые дети и userData сохраняются: строка может служить постоянным украшением без владения абзацем или атомами. Состояние static нельзя изменить. Null и запрещённые переходы вызывают ArgumentError. Нативные ошибки ресурсов/работы передаются отдельно. Добавление/удаление гостевых детей теперь работает обычными методами DisplayObjectContainer; публичного пера graphics у TextLine по-прежнему нет.

## Двунаправленные строки с контекстом абзаца

Общий движок FriBidi/HarfBuzz выдаёт глифы в визуальном порядке и
их разрешённые уровни вложенности. Для каждой строки
снимок атомов собирает визуальные интервалы пера, затем перечисляет
логические диапазоны UTF-16; позиции не выводятся из простого разворота
символов. В нативном профиле FlashVM записи идут логически, даже когда x
убывает. Граница слова визуально слева для нечётного уровня относится
к логическому концу. Кластер должен быть непрерывным визуально и иметь
один уровень; разделённая графема сливается только при смежной геометрии
и одинаковом уровне. Лист или однородная группа с одним шрифтом поддерживает переносы и
обязательные разделители: раскладка заново вычисляет уровни всего текущего
абзаца, формируя только запрошенную строку по её собственной ширине.
Разрыв скаляра, графемы или CRLF отвергается. Смешанные шрифты или краски
при bidi пока требуют одного полного однострочного абзаца; табуляция и
выравнивание при ненулевых уровнях не допускаются.
Ненулевой базовый уровень использует тот же компоновщик с направлением RTL.
Точный порядок атомов и семантика каретки исторического Player при bidi
ещё не подтверждены независимым эталоном.

[Туториал bidi из исходников](../examples/actionscript/swf10_font_metrics/BidiMovie.as)
проверяет смешанные направления, логические диапазоны, визуальный hit-test
и контекст нейтрального дефиса после переноса; [проверки хоста](../tests/avm2_fte_bidi_checks.hpp)
повторяют C-запросы после GC и проверяют пиксели независимого контура.

## Внутренние входы C90

Подключить [fte_atoms.h](../src/avm2/fte_atoms.h) и [fte_line_chain.h](../src/avm2/fte_line_chain.h). Это внутренние API. Их используют интерпретатор и нативный JIT; пока не экспортировать как стабильный ABI встраивания.

- `fvm_fte_compose_line_atoms(context, movie, element, start, width, fit, out, atoms)`: эквивалент [независимого компоновщика](AVM2_FTE_LINE_LAYOUT.ru.md), добавляет принадлежащую вызывающему таблицу `FVM_FTEAtomTable *`. Заимствовать удерживаемый вход одного контекста в потоке владельца. Свободная память выходов; успех со строкой передаёт два независимо принадлежащих результата. Завершение/недостаток ширины не передают дескрипторов. При ошибке оба выхода неизменны. Без гостевых вызовов и изменения сцены. Независимый снимок атомов отклоняет начало внутри графемы полного исходного текста, даже если индекс лежит на границе скаляра.
- `fvm_fte_compose_line_bidi(context, movie, element, start, width, fit, base_level, out, atoms)`: явный базовый уровень 0 или 1; владение и транзакционный контракт как у compose_line_atoms. Допустимый профиль с контекстом абзаца описан выше.
- `fvm_fte_atom_table_count(table)`, `fvm_fte_atom_table_get(table, index, out)`, `fvm_fte_atom_table_destroy(table)`: число (null даёт ноль), копия одной записи или освобождение своей таблицы (null допустим). Без VM, допустимы параллельные читатели до освобождения. Раскладку освобождать отдельно через [fvm_fte_line_layout_dispose](AVM2_FTE_MIXED_PAINT.ru.md#нативный-api-c90).
- `fvm_fte_line_atom_count(context, line, out)` и `fvm_fte_line_atom(context, line, index, out)`: заимствовать удерживаемую строку владельца; вернуть количество или копию атома. [`FVM_FTEAtom`](../src/avm2/fte_atoms.h#L16) содержит begin/end, x/y, width/height word_boundary (0 или 1) и разрешённый bidi_level.
- `fvm_fte_line_atom_at_char(context, line, index, out)` и `fvm_fte_line_atom_at_point(context, line, stage_x, stage_y, out)`: индекс UTF-16 или пиксели сцены. [FVM_OK](../include/flashvm/flashvm.h#L44) задаёт знаковый индекс либо −1 при промахе. Учёт бюджета, без гостевых вызовов.
- `fvm_fte_set_line_validity(context, line, value)`: заимствовать удерживаемую локальную строку и String с длиной; перед публикацией скопировать метку из памяти вне контекста. Переходы описаны выше. [FVM_OK](../include/flashvm/flashvm.h#L44) согласованно меняет связи строки/блока.

Запросы сцены и setter работают в потоке владельца. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) отклоняет несовместимые дескрипторы/индексы/переходы, не меняя выходы. [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) сообщает о запросе атомов STATIC или неподдержанной раскладке/метке; [FVM_ERROR](../include/flashvm/flashvm.h#L45) включает исчерпание бюджета; [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) — отказ аллокации. Частичный результат не публикуется.

## Ограничения и исходники

Профиль LTR допускает явный лист или [однородную группу](AVM2_FTE_GROUP_LAYOUT.ru.md); ненулевые bidi-уровни допущены для переносимых строк одношрифтового профиля без табуляции и выравнивания. Точные исторические габариты атомов (контуры или логическая область), семантику конца индекса, переиспользование строк и порядок validity/ошибок нужно сверять с исторической средой. Нет фиктивных данных атомов смешанного содержимого, полного переиспользования possiblyInvalid/recreateTextLine, встроенной графики, зеркальных событий; [навигация всего TextBlock](AVM2_FTE_BOUNDARY.ru.md) поддержана в действительном скомпонованном префиксе. Для компоновки нужен FONTS, новая опциональная зависимость не вводится.

[Разные шрифты и размеры](AVM2_FTE_MIXED_FACES.ru.md) допустимы с общей политикой шейпинга. [Разные цвета и прозрачность](AVM2_FTE_MIXED_PAINT.ru.md) используют отдельные нативные контуры; другие смешанные политики пока открыты.

[Построитель таблицы](../src/avm2/fte_atoms_snapshot.cpp) · [Запросы сцены](../src/avm2/fte_atoms_scene.cpp) · [Адаптер AS3](../src/avm2/fte_atom_methods.cpp) · [Оригинальная регрессия](../tests/avm2_fte_line_checks.hpp) · [Справочник TextLine](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/TextLine.html).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_fte_atom_table_count` | function | [src/avm2/fte_atoms.h:136](../src/avm2/fte_atoms.h#L136) |
| `fvm_fte_atom_table_destroy` | function | [src/avm2/fte_atoms.h:138](../src/avm2/fte_atoms.h#L138) |
| `fvm_fte_atom_table_get` | function | [src/avm2/fte_atoms.h:137](../src/avm2/fte_atoms.h#L137) |
| `fvm_fte_compose_line_atoms` | function | [src/avm2/fte_atoms.h:36](../src/avm2/fte_atoms.h#L36) |
| `fvm_fte_compose_line_bidi` | function | [src/avm2/fte_atoms.h:127](../src/avm2/fte_atoms.h#L127) |
| `fvm_fte_line_atom` | function | [src/avm2/fte_atoms.h:149](../src/avm2/fte_atoms.h#L149) |
| `fvm_fte_line_atom_at_char` | function | [src/avm2/fte_atoms.h:150](../src/avm2/fte_atoms.h#L150) |
| `fvm_fte_line_atom_at_point` | function | [src/avm2/fte_atoms.h:151](../src/avm2/fte_atoms.h#L151) |
| `fvm_fte_line_atom_count` | function | [src/avm2/fte_atoms.h:148](../src/avm2/fte_atoms.h#L148) |
| `fvm_fte_line_layout_dispose` | function | [src/avm2/fte_line_layout.h:102](../src/avm2/fte_line_layout.h#L102) |
| `fvm_fte_set_line_validity` | function | [src/avm2/fte_line_chain.cpp:411](../src/avm2/fte_line_chain.cpp#L411) |
| `FVM_FTEAtom` | struct | [src/avm2/fte_atoms.h:16](../src/avm2/fte_atoms.h#L16) |
| `FVM_FTEAtomTable` | struct | [src/avm2/fte_atoms_snapshot.hpp:13](../src/avm2/fte_atoms_snapshot.hpp#L13) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
