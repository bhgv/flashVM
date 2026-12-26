# SWF 10 · flash.text.engine.ElementFormat

[English](AVM2_SWF10_ELEMENT_FORMAT.md) · [Запуск примера](../examples/actionscript/swf10_element_format/README.ru.md) · [FontDescription](AVM2_SWF10_FONT_DESCRIPTION.ru.md) · [Параметры FTE](AVM2_SWF10_TEXT_OPTIONS.ru.md) · [ContentElement](AVM2_SWF10_CONTENT_ELEMENT.ru.md) · [FontMetrics](AVM2_SWF10_FONT_METRICS.ru.md) · [GroupElement](AVM2_SWF10_GROUP_ELEMENT.ru.md)

Формат объединяет описание шрифта и параметры текста в управляемом объекте AS3. Его можно подготовить независимо от раскладки текста.

```actionscript
import flash.text.engine.ElementFormat;
import flash.text.engine.FontDescription;
import flash.text.engine.Kerning;

var body:ElementFormat = new ElementFormat(new FontDescription("_serif"), 14, 0x223344);
body.kerning = Kerning.ON;
body.locked = true;
var heading:ElementFormat = body.clone();
heading.fontSize = 24;
```

## Конструктор и свойства

Необязательные аргументы конструктора идут в указанном порядке. До блокировки все поля доступны для чтения и записи.

| Свойство | Тип | По умолчанию / значения |
|---|---|---|
| fontDescription | FontDescription | Новое независимое описание по умолчанию |
| fontSize | Number | 12, неотрицательное |
| color | uint | 0 |
| alpha | Number | 1, ограничено диапазоном 0–1 |
| textRotation | String | auto (TextRotation) |
| dominantBaseline | String | roman (TextBaseline, кроме useDominantBaseline) |
| alignmentBaseline | String | useDominantBaseline (TextBaseline) |
| baselineShift | Number | 0 |
| kerning | String | on (Kerning) |
| trackingRight | Number | 0 |
| trackingLeft | Number | 0 |
| locale | String | en |
| breakOpportunity | String | auto (BreakOpportunity) |
| digitCase | String | default (DigitCase) |
| digitWidth | String | default (DigitWidth) |
| ligatureLevel | String | common (LigatureLevel) |
| typographicCase | String | default (TypographicCase) |

Если первый аргумент конструктора пропущен или равен null, создаётся новое описание по умолчанию. Формат блокирует свой FontDescription при успешном создании или замене. При замене в незаблокированном формате старое описание остаётся заблокированным. При отказе прежние поля и блокировка входного описания не меняются. Копия имеет собственный заблокированный экземпляр описания.

`locked:Boolean` изначально false. После присвоения true запись в любое свойство, в том числе в саму блокировку, вызывает Error. `clone():ElementFormat` возвращает независимый незаблокированный формат с теми же полями. Приведение типов использует идентичность нативного класса, а не произвольный Object с похожими полями.

Отрицательный размер шрифта вызывает ArgumentError 2004. Неизвестный строковый параметр — ArgumentError 2008. Null для строкового поля или setter fontDescription — TypeError 2007; несовместимый тип fontDescription — TypeError 1034. Точные исторические номера ошибок, порядок проверок, нечисловые/бесконечные числовые поля и идентичность копии не сверены с эталонным Adobe Player.

## Реализация и границы

[Нативная управляемая запись](../src/avm2/element_format.cpp) хранит все ссылки на значения и класс в видимых GC полях; интерпретатор и нативный JIT используют общие обработчики свойств и конструктора. [Проба SWF 9](../tests/fixtures/avm2/swf9_spatial_gate/TextOptionsGateMovie.as) ожидает отсутствия ElementFormat. [Тест GC](../tests/fixtures/avm2/swf10_element_format_gc/ElementFormatGCMovie.as) проверяет стили после сборки и свойства копии. Формат теперь поддерживает [getFontMetrics](AVM2_ELEMENT_FORMAT_GET_FONT_METRICS.ru.md) и листья ContentElement. Визуальная компоновка TextBlock, формирование глифов и геометрия строки предстоят. При реальной раскладке потребуется проверять NaN и бесконечность; самой раскладки пока нет.
