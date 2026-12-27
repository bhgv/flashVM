# TextLine — нативные строки FTE на сцене

[English](AVM2_SWF10_TEXT_LINE.md) · [TextBlock](AVM2_SWF10_TEXT_BLOCK.ru.md) · [Независимый компоновщик](AVM2_FTE_LINE_LAYOUT.ru.md) · [Туториал](../examples/actionscript/swf10_font_metrics/README.ru.md)

TextBlock владеет логическим абзацем; TextLine — настоящий DisplayObjectContainer, созданный из снимка сформированных глифов, а не обычный MovieClip или прямоугольник em. Начало координат строки — её базовая линия, положение задаётся через x/y. Дерево сцены, преобразования, нативный рендерер контуров и GC удерживают строку и её неизменяемую геометрию. Интерпретатор и нативный JIT вызывают единые ограниченные C-входы. Ссылки между блоком и строками отслеживаются GC в обе стороны; снятие строки со сцены само по себе не освобождает её из блока.

## Интерфейс ActionScript (SWF 10)

```as3
var block:TextBlock = new TextBlock(new TextElement("Hello", format));
var line:TextLine = block.createTextLine(null, 160);
if (line != null)
{
    line.x = 12;
    line.y = 30;
    addChild(line);
}
```

Нужно явно передать формат; он блокируется при присоединении к элементу. Зарегистрируйте или встройте требуемый шрифт до компоновки. Туториал использует оригинальную CFF-гарнитуру теста и проверяет интерпретацию и нативное исполнение. Новая зависимость от GTK или поиска системных шрифтов не вводится.

| Метод | Параметры и поведение |
|---|---|
| `createTextLine(previousLine:TextLine=null, width:Number=1000000, lineOffset:Number=0, fitSomething:Boolean=false):TextLine` | Начинает с нуля при null, иначе после действительной строки этого блока при действительном префиксе. Ширина в пикселях (0–1 000 000; отрицательная до −1 000 000 только с fitSomething). [Смещение](AVM2_FTE_START_TABS.ru.md#вход-со-смещением-и-геометрия) задаёт начало строки относительно сетки табуляции, не перемещая объект сцены. fitSomething разрешает слишком широкую первую графему. При успехе публикуется новая строка и отсоединяется прежний хвост. Возвращает null при завершении или недостатке ширины. Недостаток ширины сохраняет цепочку. |
| `releaseLines(firstLine:TextLine, lastLine:TextLine):void` | Обе границы должны принадлежать этому блоку в порядке цепочки. Освобождает включительный диапазон, очищает ссылки на блок/соседей, инвалидирует удалённые строки и оставшийся хвост. Не удаляет строку со сцены. |
| `getTextLineAtCharIndex(charIndex:int):TextLine` | Индекс UTF-16 с нуля в текущем единственном листе, включая единицы перевода строки. Возвращает действительную строку с индексом либо null для нескомпонованного/недействительного диапазона. Вне содержимого — RangeError. |
| `releaseLineCreationData():void` | В этом профиле нет сохраняемого кэша компоновки. Не меняет цепочку, сцену или контуры. |

Блок предоставляет firstLine, lastLine, firstInvalidLine и textLineCreationResult: success, emergency (принудительно более широкая строка), insufficientWidth, complete или null до компоновки/после инвалидирующей правки. Неверный аргумент или диапазон отклоняется до изменения цепочки. Отсутствие точного шрифта и неподдержанные настройки приводят к перехватываемому Error. Исчерпание ресурсов/бюджета работы — нативная ошибка, а не успешное создание строки.

## Члены TextLine

| Член | Интерпретация |
|---|---|
| textBlock, previousLine, nextLine | Управляемые ссылки только для чтения; null после освобождения или при отсутствии соседа. |
| validity | Чтение/запись: valid, invalid, пользовательская метка, static. Runtime-правка заменяет метку на invalid. STATIC отсоединяет строку и освобождает атомы, сохраняя контур. [Переходы и запросы атомов](AVM2_FTE_ATOMS.ru.md). |
| textBlockBeginIndex, rawTextLength | Начало и количество единиц UTF-16, включая перевод строки. |
| specifiedWidth, textWidth, unjustifiedTextWidth | Запрошенная, фактическая и естественная логические ширины в пикселях; см. [SpaceJustifier](AVM2_FTE_SPACE_JUSTIFIER.ru.md). Не габариты сцены. |
| ascent, descent, textHeight | Метрики в пикселях над/под латинской базовой линией; высота ascent + descent. |
| hasTabs, hasGraphicElement | Флаг реально потреблённой табуляции; false для встроенной графики в текстовом профиле. |
| atomCount | Только чтение: число сформированных атомов, STATIC вызывает Error. [Методы атомов](AVM2_FTE_ATOMS.ru.md). |
| userData | Управляемые данные для чтения/записи. Не вызывает перекомпоновку. |
| MAX_LINE_WIDTH | Статическая константа, 1 000 000 пикселей. |

Создавать через TextBlock, а не new TextLine(). Роль не предоставляет публичное перо graphics и отклоняет запись ограниченных интерактивных свойств/табуляции. Строку можно помещать в другой контейнер и добавлять или удалять гостевых детей обычными методами DisplayObjectContainer. [Атомы и validity](AVM2_FTE_ATOMS.ru.md).

## Общий внутренний C API

Подключить [fte_line_chain.h](../src/avm2/fte_line_chain.h). Внутренние C90-совместимые входы работают только в потоке владельца и ещё не являются стабильными экспортами SDK. Передавать удерживаемые объекты одного контекста, для создания — живой удерживаемый movie и свободную память выхода. При успехе удерживать или опубликовать объект результата до следующего вызова, способного запустить GC; гостевых вызовов здесь нет.

- `fvm_fte_create_text_line(context, movie, block, previous, width, offset, fit, out)`: previous — null или действительная строка, fit 0 или 1. [FVM_OK](../include/flashvm/flashvm.h#L44) задаёт out управляемым узлом сцены либо null для результата компоновки без ошибки. Независимый контур переносится в геометрию сцены и освобождается внутри.
- `fvm_fte_release_lines(context, block, first, last)`: проверяемый включительный диапазон; [FVM_OK](../include/flashvm/flashvm.h#L44) выполняет освобождение и инвалидирование по описанию, сохраняя владение сцены.
- `fvm_fte_line_at_char(context, block, index, out)`: проверяет индекс UTF-16 с длиной и возвращает соответствующую действительную строку либо null.

[FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) отклоняет несовместимые дескрипторы/настройки/диапазоны. [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48)/FVM_NOT_FOUND означают неподдержанный профиль шейпинга или отсутствие точного шрифта; [FVM_ERROR](../include/flashvm/flashvm.h#L45) включает исчерпание бюджета исполнения. [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) — отказ нативной аллокации. Выходы присваиваются только при успехе. Цепочка и данные проверяются до публикации; инкрементального кэша нет. См. [цепочку](../src/avm2/fte_line_chain.cpp) и [снимок сцены](../src/avm2/fte_line_display.cpp).

## Границы

Явно форматированный TextElement или [однородная группа](AVM2_FTE_GROUP_LAYOUT.ru.md), горизонтальный латинский LTR либо [bidi с контекстом абзаца](AVM2_FTE_ATOMS.ru.md), штатный векторный путь без хинтинга, без отдельного базового шрифта, SpaceJustifier ([межсловной профиль](AVM2_FTE_SPACE_JUSTIFIER.ru.md), без межбуквенного растяжения), [стандартная или явная сетка с привязками](AVM2_FTE_START_TABS.ru.md); 16 384 байта UTF-8 / 4 096 скаляров Unicode на лист. Прочие смешанные параметры и встроенная графика, остальные режимы выравнивания, повороты, перенос смешанного bidi и сложный bidi, явные базовые шрифты/смещения пока не реализованы. [Атомы, границы слов и setter validity/STATIC](AVM2_FTE_ATOMS.ru.md) поддержаны в данном профиле. [Навигация всего TextBlock](AVM2_FTE_BOUNDARY.ru.md) поддержана в действительном скомпонованном префиксе; зеркальные области, точное инкрементальное переиспользование и порядок исторических ошибок остаются открытыми. Полная совместимость FTE Player 10 не заявляется.

[Разные шрифты и размеры](AVM2_FTE_MIXED_FACES.ru.md) допустимы с общей политикой шейпинга. [Разные цвета и прозрачность](AVM2_FTE_MIXED_PAINT.ru.md) используют отдельные нативные контуры; другие смешанные политики пока открыты.

[Справочник TextLine Adobe AIR SDK](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/TextLine.html) · [Справочник TextBlock](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/TextBlock.html).
[Привязки START/CENTER/END/DECIMAL](AVM2_FTE_START_TABS.ru.md) поддержаны при положительном и отрицательном lineOffset в горизонтальном LTR-профиле.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_fte_create_text_line` | function | [src/avm2/fte_line_chain.cpp:292](../src/avm2/fte_line_chain.cpp#L292) |
| `fvm_fte_line_at_char` | function | [src/avm2/fte_line_chain.cpp:334](../src/avm2/fte_line_chain.cpp#L334) |
| `fvm_fte_release_lines` | function | [src/avm2/fte_line_chain.cpp:318](../src/avm2/fte_line_chain.cpp#L318) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
