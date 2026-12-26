# SWF 10 · [FontDescription](AVM2_SWF10_FONT_DESCRIPTION.ru.md) · [ElementFormat](AVM2_SWF10_ELEMENT_FORMAT.ru.md) · Параметры flash.text.engine

[English](AVM2_SWF10_TEXT_OPTIONS.md) · [Урок](../examples/actionscript/swf10_text_options/README.ru.md) · [Встроенные CFF](AVM2_SWF10_FONT4.ru.md) · [ContentElement](AVM2_SWF10_CONTENT_ELEMENT.ru.md)

Чтобы определить тип шрифта, сравните `face.fontType` с `FontLookup.EMBEDDED_CFF`. Здесь `face` — результат `Font.enumerateFonts(false)` по выбранному индексу. Константы имеют тип String и принадлежат классам. Например, `FontWeight.BOLD` даёт строку `"bold"`. Значение нельзя заменить, попытка записи вызывает ReferenceError 1074. Константа обнаруживается через `in` и `hasOwnProperty`, но не перечисляется.

В SWF 9 статическая ссылка на класс из таблицы отклоняется до первого кадра. Для проверки без статической зависимости используйте `ApplicationDomain.currentDomain.hasDefinition("flash.text.engine.FontLookup")`. Результат в SWF 9 — false. Запрос отсутствующего класса через `getDefinitionByName` вызывает ReferenceError 1065.

| Класс | Статическая константа → строка |
|---|---|
| `BreakOpportunity` | `ALL` → `all`, `ANY` → `any`, `AUTO` → `auto`, `NONE` → `none` |
| `CFFHinting` | `HORIZONTAL_STEM` → `horizontalStem`, `NONE` → `none` |
| `DigitCase` | `DEFAULT` → `default`, `LINING` → `lining`, `OLD_STYLE` → `oldStyle` |
| `DigitWidth` | `DEFAULT` → `default`, `PROPORTIONAL` → `proportional`, `TABULAR` → `tabular` |
| `FontLookup` | `DEVICE` → `device`, `EMBEDDED_CFF` → `embeddedCFF` |
| `FontPosture` | `ITALIC` → `italic`, `NORMAL` → `normal` |
| `FontWeight` | `BOLD` → `bold`, `NORMAL` → `normal` |
| `JustificationStyle` | `PRIORITIZE_LEAST_ADJUSTMENT` → `prioritizeLeastAdjustment`, `PUSH_IN_KINSOKU` → `pushInKinsoku`, `PUSH_OUT_ONLY` → `pushOutOnly` |
| `Kerning` | `AUTO` → `auto`, `OFF` → `off`, `ON` → `on` |
| `LigatureLevel` | `COMMON` → `common`, `EXOTIC` → `exotic`, `MINIMUM` → `minimum`, `NONE` → `none`, `UNCOMMON` → `uncommon` |
| `LineJustification` | `ALL_BUT_LAST` → `allButLast`, `ALL_INCLUDING_LAST` → `allIncludingLast`, `UNJUSTIFIED` → `unjustified` |
| `RenderingMode` | `CFF` → `cff`, `NORMAL` → `normal` |
| `TabAlignment` | `CENTER` → `center`, `DECIMAL` → `decimal`, `END` → `end`, `START` → `start` |
| `TextBaseline` | `ASCENT` → `ascent`, `DESCENT` → `descent`, `IDEOGRAPHIC_BOTTOM` → `ideographicBottom`, `IDEOGRAPHIC_CENTER` → `ideographicCenter`, `IDEOGRAPHIC_TOP` → `ideographicTop`, `ROMAN` → `roman`, `USE_DOMINANT_BASELINE` → `useDominantBaseline` |
| `TextLineCreationResult` | `COMPLETE` → `complete`, `EMERGENCY` → `emergency`, `INSUFFICIENT_WIDTH` → `insufficientWidth`, `SUCCESS` → `success` |
| `TextLineValidity` | `INVALID` → `invalid`, `POSSIBLY_INVALID` → `possiblyInvalid`, `STATIC` → `static`, `VALID` → `valid` |
| `TextRotation` | `AUTO` → `auto`, `ROTATE_0` → `rotate0`, `ROTATE_180` → `rotate180`, `ROTATE_270` → `rotate270`, `ROTATE_90` → `rotate90` |
| `TypographicCase` | `CAPS` → `caps`, `CAPS_AND_SMALL_CAPS` → `capsAndSmallCaps`, `DEFAULT` → `default`, `LOWERCASE` → `lowercase`, `SMALL_CAPS` → `smallCaps`, `TITLE` → `title`, `UPPERCASE` → `uppercase` |

## Граница реализации

Эти 18 классов задают словарь из 65 параметров SWF 10. Выбор `DEVICE` сам по себе не даёт доступ к системным шрифтам. Наличие `TextLineCreationResult.SUCCESS` не означает, что TextBlock умеет создавать строки. Более поздний `ALL_BUT_MANDATORY_BREAK` не входит в этот набор. Используйте [нативную раскладку](TEXT_LAYOUT.ru.md) для работы с текстом и контурами.

Интерпретатор и JIT используют один [каталог констант](../src/avm2/display_options.cpp#L219), [общую проверку версии](../src/avm2/builtin_version.hpp#L27) и [поиск класса](../src/avm2/display_options.cpp#L290). Строковые литералы принадлежат VM, вызов не создаёт ресурсов хоста. [Проверка SWF 9](../tests/fixtures/avm2/swf9_spatial_gate/TextOptionsGateMovie.as) · [Проверка статического допуска](../tests/avm2_graphics_options_admission.cpp).
