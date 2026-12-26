# ElementFormat.getFontMetrics()

[English](AVM2_ELEMENT_FORMAT_GET_FONT_METRICS.md) · [ElementFormat](AVM2_SWF10_ELEMENT_FORMAT.ru.md) · [Поля FontMetrics и C API](AVM2_SWF10_FONT_METRICS.ru.md) · [Урок](../examples/actionscript/swf10_font_metrics/README.ru.md)

## Синтаксис

```actionscript
public function getFontMetrics():FontMetrics
```

Параметров нет. Доступен начиная с SWF 10. Получатель может быть заблокированным или нет. Метод не меняет его: читает fontDescription (имя, вес, наклон, fontLookup) и fontSize. Для embeddedCFF используется поиск в словаре активного фильма, затем в явном реестре шрифтов, с прежним регистронезависимым сравнением CFF. Для device — точное имя с длиной и начертание, зарегистрированные владельцем через [fvm_standard_text_register_font_variant](../include/flashvm/standard_text.h#L41). Нет неявной подстановки общего семейства.

## Результат и ошибки

Новые FontMetrics и Rectangle emBox, независимые от последующих изменений стиля и шрифта. Числа описаны в [контракте полей](AVM2_SWF10_FONT_METRICS.ru.md); неизвестные необязательные метрики — NaN. Допустим нулевой размер, максимум 4096 пикселей в этом профиле. Неверный размер, NaN или выход за пределы вызывают ArgumentError 2004. Лишние аргументы — ArgumentError 1063. При отсутствии шрифта или отключённом FONTS возникает Error (errorID 0); ошибки памяти, отмены и бюджета нативной операции передаются вызывающему. Исторический порядок ошибок пока не подтверждён. Временный дескриптор шрифта закрывается до возврата. Вызов синхронный в потоке владельца VM, без новых операций доступа к ОС или асинхронных действий.

## Пример

```actionscript
import flash.text.engine.ElementFormat;
import flash.text.engine.FontDescription;
import flash.text.engine.FontMetrics;
var f:ElementFormat = new ElementFormat(new FontDescription("FVM Device", "bold"), 20);
var m:FontMetrics = f.getFontMetrics();
trace(m.emBox.width);
```

До выполнения фильма зарегистрируйте семейство и жирное начертание в C-хосте. См. [тест хоста](../tests/avm2_font_metrics_device.cpp) и [урок](../examples/actionscript/swf10_font_metrics/README.ru.md). Для сценария встроенного CFF системный шрифт не нужен.

[Нативная реализация](../src/avm2/font_metrics_value.cpp) · [Исторический API](https://airsdk.dev/reference/actionscript/3.0/flash/text/engine/ElementFormat.html#getFontMetrics())

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_standard_text_register_font_variant` | function | [include/flashvm/standard_text.h:41](../include/flashvm/standard_text.h#L41) |
<!-- source-links:end -->
