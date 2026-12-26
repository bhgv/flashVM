# SWF 10 · flash.text.engine.FontDescription

[English](AVM2_SWF10_FONT_DESCRIPTION.md) · [Урок](../examples/actionscript/swf10_font_description/README.ru.md) · [Значения параметров](AVM2_SWF10_TEXT_OPTIONS.ru.md) · [Встраивание шрифта](AVM2_SWF10_FONT4.ru.md) · [FontMetrics](AVM2_SWF10_FONT_METRICS.ru.md)

Сохраните параметры шрифта для нескольких надписей. Перед выбором начертания проверьте его наличие. В этом фрагменте предполагается словарь из [Font4Movie](../examples/actionscript/swf10_font4/Font4Movie.as).

```actionscript
import flash.text.engine.FontDescription;
import flash.text.engine.FontLookup;
import flash.text.engine.FontPosture;
import flash.text.engine.FontWeight;

var title:FontDescription = new FontDescription("FVM Shapes",
    FontWeight.BOLD, FontPosture.ITALIC, FontLookup.EMBEDDED_CFF);
var available:Boolean = FontDescription.isFontCompatible(
    title.fontName, title.fontWeight, title.fontPosture);
title.locked = true;
var subtitle:FontDescription = title.clone();
subtitle.fontWeight = FontWeight.NORMAL;
```

## Конструктор и свойства

Аргументы — необязательные строки в порядке таблицы. До блокировки параметры можно менять через одноимённые свойства.

| Свойство | По умолчанию | Допустимые значения |
|---|---|---|
| `fontName` | `"_serif"` | String |
| `fontWeight` | `"normal"` | FontWeight |
| `fontPosture` | `"normal"` | FontPosture |
| `fontLookup` | `"device"` | FontLookup |
| `renderingMode` | `"cff"` | RenderingMode |
| `cffHinting` | `"horizontalStem"` | CFFHinting |

- Начальное значение `locked:Boolean` равно false. После установки true любая запись в эти поля, включая саму блокировку, вызывает Error. Точный исторический номер ошибки блокировки не проверен.
- `clone():FontDescription` копирует все шесть строк и возвращает объект без блокировки. После изменения подзаголовка заголовок остаётся жирным.
- Неизвестный параметр вызывает ArgumentError 2008. При передаче null вместо строки эта реализация выдаёт TypeError 2007. После отказа сохраняется прежнее значение поля.

## Проверка семейства

`static isFontCompatible(fontName:String, fontWeight:String, fontPosture:String):Boolean` проверяет словарь CFF фильма и зарегистрированные шрифты. Регистр игнорируется только для букв ASCII. Должны совпасть оба признака начертания. Обычный шрифт TextField не подходит. Наличие отдельных символов проверяйте через `Font.hasGlyphs`. Поиск не обращается к установленным шрифтам.

[Общий код интерпретатора и JIT](../src/avm2/font_description.cpp) передаёт заимствованную строку с длиной и флаги начертания во [внутренний C ABI](../src/avm2/font_lookup.h). [Поиск](../src/avm2/font.cpp#L422) учитывает каждый шрифт в бюджете вызова и при ошибке сохраняет выходное значение. В [пробе SWF 9](../tests/fixtures/avm2/swf9_spatial_gate/TextOptionsGateMovie.as) ожидается отсутствие класса.

getFontMetrics теперь измеряет точные начертания, зарегистрированные хостом. Автоматический поиск шрифтов ОС, вёрстка строк и сравнение с историческим плеером остаются открытыми. [Справочник](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/FontDescription.html) · [Журнал](SWF_HOST_LIMITS.ru.md).

Используйте [ElementFormat](AVM2_SWF10_ELEMENT_FORMAT.ru.md), чтобы объединить описание с размером, цветом, типографикой и параметрами вёрстки.
