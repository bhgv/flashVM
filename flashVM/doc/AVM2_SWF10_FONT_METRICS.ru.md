# SWF 10 · FontMetrics

[English](AVM2_SWF10_FONT_METRICS.md) · [ElementFormat](AVM2_SWF10_ELEMENT_FORMAT.ru.md) · [getFontMetrics](AVM2_ELEMENT_FORMAT_GET_FONT_METRICS.ru.md) · [Исполняемые уроки](../examples/actionscript/swf10_font_metrics/README.ru.md) · [GroupElement](AVM2_SWF10_GROUP_ELEMENT.ru.md)

FontMetrics — изменяемый снимок проектных метрик шрифта в размере, заданном ElementFormat. В отличие от раскладки текста, снимок не содержит строку, позиции глифов или узел сцены. Он задаёт квадрат em, оформление базовой линии и размещение индексов для будущего компоновщика строк. Допускаются девять исходных полей SWF 10; более поздние свойство и аргумент lineGap пока не открыты.

## Создайте собственный снимок

```actionscript
import flash.geom.Rectangle;
import flash.text.engine.FontMetrics;

var m:FontMetrics = new FontMetrics(new Rectangle(0, -16, 20, 20),
    -5, 1, 2, 1, 3, 0.5, -8, 0.6);
trace(m.emBox.height);
m.underlineThickness = 2;
```

Все девять аргументов обязательны в показанном порядке. Это же открытые изменяемые поля; переданный Rectangle удерживается без копирования (null допустим). Числовые поля принимают обычные значения Number AS3. Несовместимое присвоение Rectangle вызывает TypeError 1034; неизвестные поля — ReferenceError 1056; класс закрытый. При измерении метод создаёт новый Rectangle, независимый даже от другого снимка того же стиля.

## Поля и единицы

| Свойство | Тип | Смысл и источник |
| --- | --- | --- |
| emBox | Rectangle | x=0, y — отрицательная масштабированная высота ascender; ширина и высота равны заданному размеру em. Это соглашение FlashVM, не габариты контуров глифов. |
| strikethroughOffset | Number | OS/2 yStrikeoutPosition с отрицательным знаком для оси y вниз. |
| strikethroughThickness | Number | Полная толщина из OS/2 yStrikeoutSize. |
| underlineOffset | Number | Отрицательная координата центра подчёркивания, нормализованная FreeType. |
| underlineThickness | Number | Полная проектная толщина подчёркивания, нормализованная FreeType. |
| subscriptOffset | Number | OS/2 ySubscriptYOffset, положительный вниз. |
| subscriptScale | Number | OS/2 ySubscriptYSize, делённое на unitsPerEm. |
| superscriptOffset | Number | Отрицательный OS/2 ySuperscriptYOffset. |
| superscriptScale | Number | OS/2 ySuperscriptYSize, делённое на unitsPerEm. |

Все размерные величины — в пикселях относительно базовой линии, коэффициенты масштаба безразмерны. Необязательные отсутствующие метрики представлены NaN (также неположительные проектные толщины и масштабы), без вымышленных смещений. При нулевом размере доступные длины равны нулю, коэффициенты неизменны. Сам конструктор не навязывает эту интерпретацию явно переданным числам.

## Общая нативная архитектура

Внутренний интерфейс C90 [font_fte_metrics.h](../src/capi/font_fte_metrics.h) объявляет [FVM_FTEFontMetrics](../src/capi/font_fte_metrics.h#L19) и [`fvm_font_fte_metrics`](../src/capi/font_fte_metrics.cpp#L15). Он копирует масштабированные проектные данные без выделения управляемых значений и растеризации. Вход: заимствованный дескриптор шрифта в потоке владельца, размер в пикселях [0,4096], указатель для результата. Неверные аргументы дают INVALID_ARGUMENT, отсутствие контурного шрифта или NO_FONTS — UNSUPPORTED. При отказе результат не меняется. Необязательные поля допускают NaN; внутреннее line_gap берётся из OS/2 sTypoLineGap (иначе высота минус ascender плюс descender) для будущей раскладки. Публичный ABI не изменён. [Реализация](../src/capi/font_fte_metrics.cpp).

[Поиск шрифта владельца/фильма](../src/avm2/font_lookup.h) [`fvm_avm2_font_metrics`](../src/avm2/font_lookup.cpp#L241) принимает имя с длиной, флаги начертания, признак embedded 0 или 1, размер и результат. Переиспользует поиск каталога CFF для isFontCompatible или зарегистрированные слоты контекста, учитывает бюджет работы и открывает/закрывает независимый нативный шрифт. NOT_FOUND означает отсутствие, NO_FONTS возвращает UNSUPPORTED; ошибки памяти и бюджета передаются вызывающему. Сериализуйте доступ в потоке владельца VM, удерживайте фильм и входные данные. Системные службы поиска шрифтов не вызываются. Интерпретатор и настоящий JIT используют одну [реализацию управляемого значения](../src/avm2/font_metrics_value.cpp).

## Границы

Только точные зарегистрированные начертания хоста и настоящий встроенный CFF; нет автоматического поиска шрифтов ОС, подстановки начертаний, таблиц базовых линий CJK, раскладки или шейпинга этим классом. Поведение исторического Adobe Player при отсутствии шрифта, необязательных метрик и размещении emBox пока не сверено. См. [исторический справочник Adobe/AIR](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/FontMetrics.html) и [журнал проверок](SWF_HOST_LIMITS.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm2_font_metrics` | function | [src/avm2/font_lookup.cpp:241](../src/avm2/font_lookup.cpp#L241) |
| `fvm_font_fte_metrics` | function | [src/capi/font_fte_metrics.cpp:15](../src/capi/font_fte_metrics.cpp#L15) |
| `FVM_FTEFontMetrics` | struct | [src/capi/font_fte_metrics.h:19](../src/capi/font_fte_metrics.h#L19) |
<!-- source-links:end -->
