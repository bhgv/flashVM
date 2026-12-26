# SWF 10 · ContentElement, TextElement и GraphicElement

[English](AVM2_SWF10_CONTENT_ELEMENT.md) · [Исполняемый урок AS3](../examples/actionscript/swf10_content_element/README.ru.md) · [ElementFormat](AVM2_SWF10_ELEMENT_FORMAT.ru.md) · [Параметры FTE](AVM2_SWF10_TEXT_OPTIONS.ru.md) · [GroupElement](AVM2_SWF10_GROUP_ELEMENT.ru.md) · [FontMetrics](AVM2_SWF10_FONT_METRICS.ru.md)

Лист содержимого FTE описывает фрагмент текста либо встроенный объект до раскладки абзаца. В отличие от TextField, лист сам не является узлом сцены. Создавайте TextElement или GraphicElement; создание абстрактного ContentElement вызывает ArgumentError. Оба поддерживают ссылочный тип ContentElement и могут храниться в Vector.<ContentElement>. Эти классы и специализация вектора допускаются в SWF 10 и выше, но не SWF 9.

```actionscript
import flash.text.engine.ContentElement;
import flash.text.engine.ElementFormat;
import flash.text.engine.TextElement;

var style:ElementFormat = new ElementFormat(null, 18);
var run:TextElement = new TextElement("Hello", style);
run.replaceText(0, 5, "Привет");
var content:ContentElement = run;
trace(content.text, style.locked);
```

## Контракты конструкторов

```actionscript
TextElement(text:String = null, elementFormat:ElementFormat = null,
    eventMirror:EventDispatcher = null, textRotation:String = "rotate0")
GraphicElement(graphic:DisplayObject = null, elementWidth:Number = 15,
    elementHeight:Number = 15, elementFormat:ElementFormat = null,
    eventMirror:EventDispatcher = null, textRotation:String = "rotate0")
```

Успешный конструктор или присвоение `elementFormat` блокирует переданный стиль без копирования. Допустим null. Замена стиля не разблокирует старый. Конструктор проверяет все приведённые аргументы до публикации объекта и блокировки стиля. Несовместимый тип вызывает TypeError 1034; неверный поворот — ArgumentError 2008. Лишние аргументы — ArgumentError 1063.

## Свойства ContentElement

| Свойство | Доступ | Начальное значение / смысл |
| --- | --- | --- |
| elementFormat:ElementFormat | чтение/запись | null; удерживается и блокируется при присоединении |
| eventMirror:EventDispatcher | чтение/запись | null; удерживаемый диспетчер, доставка требует TextLine |
| textRotation:String | чтение/запись | rotate0; также rotate90, rotate180, rotate270, auto отклоняется |
| userData:* | чтение/запись | null; произвольное удерживаемое значение |
| rawText:String | чтение | исходная строка с длиной и маркерами графики; null для пустого неинициализированного листа |
| text:String | чтение | видимый текст без U+FDEF; запись только у TextElement |
| groupElement:GroupElement | чтение | непосредственный родитель или null |
| textBlock:TextBlock | чтение | [владеющий блок](AVM2_SWF10_TEXT_BLOCK.ru.md) или null у свободного листа |
| textBlockBeginIndex:int | чтение | живой индекс UTF-16 или -1 у свободного листа |

Фиксированная константа `ContentElement.GRAPHIC_ELEMENT:uint = 0xFDEF` маркирует логическое место графики. Фиксированные свойства и `replaceText` не перечисляются. Запись в поле только для чтения отклоняется с ReferenceError 1074. Неизвестное поле — с ReferenceError 1056. Нативный маркер — одна единица UTF-16, даже при null в graphic. Строка TextElement со значением null остаётся null до редактирования.

## TextElement.replaceText(beginIndex:int, endIndex:int, newText:String):void

Метод редактирует полуинтервал [beginIndex, endIndex) в текущем видимом тексте. Смещения считают единицы UTF-16, а не байты UTF-8, графемы или глифы. Равные индексы означают вставку, null — удаление, конец может совпадать с длиной. Прежний текст не меняется при отказе проверки диапазона, бюджета или выделения памяти. При отрицательном, обратном или выходящем за пределы диапазоне — RangeError 2006. Каждая единица суррогатной пары может заменяться отдельно; NUL и непарные суррогаты сохраняются. Буквальный U+FDEF — зарезервированный маркер и удаляется из видимого текста; данная версия заменяет диапазон именно видимой строки.

## Свойства GraphicElement

`graphic:DisplayObject` удерживает изображение или объект сцены и допускает null. `elementWidth:Number` и `elementHeight:Number` хранят независимые размеры резервируемого места в пикселях. Изначально оба равны 15. Изменение полей не масштабирует и не переносит объект. TextLine ещё не создаётся, поэтому setter не присоединяет объект к строке и не доставляет события диспетчеру. Проверка числовых размеров для раскладки ещё не реализована.

## Общие нативные помощники текста

[Внутренний заголовок C90](../src/avm2/content_text.h) объявляет [fvm_fte_replace_text](../src/avm2/content_text.h#L27), [fvm_fte_visible_text](../src/avm2/content_text.h#L35) и маркер графики. [Реализация](../src/avm2/content_text.cpp) использует [`fvm_value_get_utf16`](../include/flashvm/value.h#L80) и [`fvm_value_string_utf16`](../include/flashvm/value.h#L73), бюджет нативной работы и временный буфер. Вызов выполняется потоком-владельцем контекста с удерживаемыми значениями; без вызовов хоста, переключения потоков и файловых операций. При успехе результат принадлежит контексту (либо заимствует неизменённое удерживаемое raw для функции видимого текста). Неверные аргументы/диапазон дают [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47); исчерпание бюджета или другая нативная ошибка — [FVM_ERROR](../include/flashvm/flashvm.h#L45); отказ выделения памяти — [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46). При ошибке `out` не меняется. Новой версии публичного ABI не заявляется.

[Управляемые нативные записи](../src/avm2/content_element.cpp) хранят стили, диспетчеры, графику и пользовательские данные в видимых сборщику полях. Интерпретатор и JIT вызывают общие обработчики. [Тест C90](../tests/avm2_content_text.c) покрывает точные единицы текста, корни, неверные диапазоны и исчерпание бюджета. [Двухтактовый SWF](../tests/fixtures/avm2/swf10_content_element_gc/ContentElementGCMovie.as) проверяет удержание через типизированный вектор.

## Оставшиеся возможности и источники

GroupElement и FontMetrics реализованы в связанных главах. [Нативная строка TextLine](AVM2_SWF10_TEXT_LINE.ru.md) поддерживает один форматированный TextElement с настоящими контурами; смешанное содержимое, доставка зеркальных событий и расширенная раскладка глифов FTE ещё не реализованы. Историческое поведение Adobe для буквального маркера/null, точных номеров ошибок и порядка проверок аргументов не сверено с установленным Player. Тесты подтверждают описанный контракт FlashVM. Сигнатуры проверены по открытым справочникам [ContentElement](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/ContentElement.html), [TextElement](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/TextElement.html) и [GraphicElement](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/GraphicElement.html).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `fvm_fte_replace_text` | function | [src/avm2/content_text.cpp:59](../src/avm2/content_text.cpp#L59) |
| `fvm_fte_visible_text` | function | [src/avm2/content_text.cpp:136](../src/avm2/content_text.cpp#L136) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `fvm_value_get_utf16` | function | [include/flashvm/value.h:80](../include/flashvm/value.h#L80) |
| `fvm_value_string_utf16` | function | [include/flashvm/value.h:73](../include/flashvm/value.h#L73) |
<!-- source-links:end -->
