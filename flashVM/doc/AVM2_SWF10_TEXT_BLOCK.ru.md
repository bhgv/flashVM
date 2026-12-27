# SWF 10 · TextBlock и настройки абзаца

[English](AVM2_SWF10_TEXT_BLOCK.md) · [ContentElement](AVM2_SWF10_CONTENT_ELEMENT.ru.md) · [GroupElement](AVM2_SWF10_GROUP_ELEMENT.ru.md) · [Исполняемый урок](../examples/actionscript/swf10_text_block/README.ru.md)

TextBlock задаёт владение содержимым и настройки абзаца до визуальной компоновки строк. Он удерживает корневой элемент (текст, графику или группу). Эти объекты работают без системного шрифта, оконного интерфейса и FONTS. Классы и Vector.<TabStop> доступны с SWF 10.

## Конструктор и свойства

```actionscript
TextBlock(content:ContentElement = null, tabStops:Vector.<TabStop> = null,
    textJustifier:TextJustifier = null, lineRotation:String = "rotate0",
    baselineZero:String = "roman", bidiLevel:int = 0,
    applyNonLinearFontScaling:Boolean = true,
    baselineFontDescription:FontDescription = null, baselineFontSize:Number = 12)
```

| Свойство | Тип | Доступ и назначение |
| --- | --- | --- |
| content | ContentElement | Чтение/запись: сильная ссылка на корень или null. |
| tabStops | Vector.<TabStop> | Чтение/запись: независимая глубокая копия или null. |
| textJustifier | TextJustifier | Чтение/запись: независимая копия настроек. Null в конструкторе выбирает SpaceJustifier("en"). |
| lineRotation | String | Чтение/запись: rotate0, rotate90, rotate180, rotate270. |
| baselineZero | String | Чтение/запись: именованная базовая линия (не useDominantBaseline). |
| bidiLevel | int | Чтение/запись: неотрицательный уровень вложения; компоновка принимает 0 или 1, ненулевые уровни в [строке с контекстом абзаца](AVM2_FTE_ATOMS.ru.md). |
| applyNonLinearFontScaling | Boolean | Чтение/запись: запрошенная политика масштабирования. |
| baselineFontDescription | FontDescription | Чтение/запись: удерживаемое описание или null. |
| baselineFontSize | Number | Чтение/запись: неотрицательный размер в пикселях. |
| userData | * | Чтение/запись: удерживаемые произвольные данные, изначально null. |
| firstLine, lastLine, firstInvalidLine | TextLine | Только чтение: null до появления строк. |
| textLineCreationResult | String | Только чтение: null до создания строки. |

Удерживаемый корень должен быть конкретным элементом без родителя или другого блока-владельца. Повторное присоединение того же корня безопасно. Перед переносом в другой блок или группу явно отсоедините его присвоением null. Отказ не меняет прежний корень и связи. Присоединение сохраняет идентичность детей и их форматирование. Сильные видимые GC ссылки удерживают блок и корень в обе стороны. Потомки находят блок по цепочке родителей, а логический индекс начала считает единицы UTF-16 предшествующих поддеревьев, включая маркер U+FDEF каждого GraphicElement. У свободного элемента блок null, индекс -1. Редактирование дерева или текста листа сразу меняет последующие индексы без устаревшего кеша.

## TabStop

```actionscript
TabStop(alignment:String = "start", position:Number = 0,
    decimalAlignmentToken:String = "")
```

Три поля конструктора доступны для записи. Выравнивание: start, center, end, decimal. Позиция — неотрицательное смещение в пикселях, токен — строка с длиной для десятичного выравнивания. [Компоновка табуляции](AVM2_FTE_START_TABS.ru.md) использует явные позиции START/CENTER/END/DECIMAL; [контракт](FVM_FTE_COMPOSE_LINE_ALIGNED_TABS.ru.md) описывает ограничения токена и привязки. TextBlock требует строго возрастающих позиций и конкретных ненулевых объектов TabStop. При чтении и записи выполняется копирование вектора и всех записей табуляции: изменения возвращённого объекта не влияют на блок. Независимый вектор сохраняет обычное поведение типизированного Vector.

## TextJustifier, SpaceJustifier и EastAsianJustifier

```actionscript
SpaceJustifier(locale:String = "en", lineJustification:String = "unjustified",
    letterSpacing:Boolean = false)
EastAsianJustifier(locale:String = "ja", lineJustification:String = "allButLast",
    justificationStyle:String = "pushInKinsoku")
TextJustifier.getJustifierForLocale(locale:String):TextJustifier
clone():TextJustifier
```

TextJustifier — абстрактный класс. Конкретные экземпляры удерживают locale (только чтение) и lineJustification (чтение/запись: unjustified, allButLast, allIncludingLast). SpaceJustifier добавляет изменяемое letterSpacing; EastAsianJustifier — justificationStyle (pushInKinsoku, pushOutOnly, prioritizeLeastAdjustment). Локаль — ненулевая строка длиной не менее двух единиц UTF-16. Фабрика выбирает EastAsianJustifier по первичному тегу ja/zh/ko, в остальных случаях SpaceJustifier. Копия сохраняет конкретный тип и все поля SWF 10; её изменения независимы от оригинала. Блок копирует выравниватель при чтении и записи, в данном профиле отклоняя присваивание null.

Несовместимый тип даёт TypeError; неверные параметры, отрицательные позиции/размер/уровень, неверная локаль, неупорядоченные табуляторы и занятые корни — ArgumentError. Фиксированные свойства только для чтения и неизвестные имена не становятся динамическими.

## Общее внутреннее C API

[fte_block.h](../src/avm2/fte_block.h) объявляет [`fvm_fte_block_content`](../src/avm2/fte_block.cpp#L10) (контекст, удерживаемый блок, удерживаемая замена) и [`fvm_fte_content_location`](../src/avm2/content_group_tree.cpp#L391) (контекст, удерживаемый элемент, выход блока, выход индекса long). Вызовы выполняются в потоке владельца. Первый публикует подготовленные ссылки без аллокаций и гостевого кода. Второй считает предшествующие поддеревья существующим ограниченным по бюджету обходом. [`FVM_OK`](../include/flashvm/flashvm.h#L44) подтверждает результат; [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) отклоняет неверное владение или ввод; [`FVM_ERROR`](../include/flashvm/flashvm.h#L45) и [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) означают исчерпание работы/размера или памяти. Ошибка не меняет результаты. Заголовок внутренний, не экспортируемый SDK ABI.

[Конфигурация](../src/avm2/fte_config.cpp) · [глубокие копии](../src/avm2/fte_tabs.cpp) · [владение](../src/avm2/fte_block.cpp) · [логические индексы](../src/avm2/content_group_tree.cpp) · [прямой нативный/GC тест](../tests/avm2_group_tree.cpp). Интерпретатор и нативный JIT обращаются к единым обработчикам и управляемым полям.

## Оставшаяся совместимость

[Нативные строки TextLine](AVM2_SWF10_TEXT_LINE.ru.md) используют [компоновщик](AVM2_FTE_LINE_LAYOUT.ru.md) для явного горизонтального профиля листа или [однородной группы](AVM2_FTE_GROUP_LAYOUT.ru.md). Создание, освобождение, поиск строки и инвалидирование реализованы; [запросы атомов TextLine и границ слов](AVM2_FTE_ATOMS.ru.md) поддержаны для профиля листа или [однородной группы](AVM2_FTE_GROUP_LAYOUT.ru.md); [навигация всего TextBlock](AVM2_FTE_BOUNDARY.ru.md) поддержана в действительном скомпонованном префиксе; расширенная табуляция и сложные режимы выравнивания пока нет. [SpaceJustifier](AVM2_FTE_SPACE_JUSTIFIER.ru.md) поддерживает межсловные режимы allButLast/allIncludingLast в одноформатном абзаце LTR. Более поздние поля AIR/Flash и recreateTextLine не допущены. Исторический порядок ошибок и точная совместимость требуют эталонной проверки.

[Разные шрифты и размеры](AVM2_FTE_MIXED_FACES.ru.md) допустимы с общей политикой шейпинга. [Разные цвета и прозрачность](AVM2_FTE_MIXED_PAINT.ru.md) используют отдельные нативные контуры; другие смешанные политики пока открыты.

Сигнатуры: [TextBlock](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/TextBlock.html), [TabStop](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/TabStop.html), [TextJustifier](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/TextJustifier.html), [SpaceJustifier](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/SpaceJustifier.html), [EastAsianJustifier](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/EastAsianJustifier.html).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_fte_block_content` | function | [src/avm2/fte_block.cpp:10](../src/avm2/fte_block.cpp#L10) |
| `fvm_fte_content_location` | function | [src/avm2/content_group_tree.cpp:391](../src/avm2/content_group_tree.cpp#L391) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
<!-- source-links:end -->
