# SWF 10 · [FontDescription](AVM2_SWF10_FONT_DESCRIPTION.ru.md) · DefineFont4 и flash.text.Font

[English](AVM2_SWF10_FONT4.md) · [FontLookup.EMBEDDED_CFF](AVM2_SWF10_TEXT_OPTIONS.ru.md) · [C API](FVM_SWF_FONT4_OPEN.ru.md) · [Запуск примера](../examples/actionscript/swf10_font4/README.ru.md)

Приложение может проверить, есть ли во встроенном шрифте все символы надписи, без перечисления системных шрифтов. Начиная с SWF 10 загрузчик принимает DefineFont4 (тег 91) верхнего уровня. В примере SymbolClass связывает символ словаря 42 с подклассом `ShapesFont`.

```actionscript
var face:Font = new ShapesFont();
Font.registerFont(ShapesFont);
trace(face.fontName, face.fontStyle, face.fontType);
trace(face.hasGlyphs("AБ"), face.hasGlyphs("Z"));
```

| Член AS3 | Результат в примере |
|---|---|
| `fontName`, `fontStyle` | Имя и биты начертания берутся из тега. Два установленных бита дают `boldItalic`. |
| `fontType`, `FontType.EMBEDDED_CFF` | Оба дают `"embeddedCFF"`. Статическая константа принадлежит классу и не перечисляется. В SWF 9 её нет, прямое чтение вызывает ReferenceError 1069. |
| `Font.registerFont(font:Class):void` | Передайте связанный класс. Повторная регистрация того же шрифта не добавляет дубликат. |
| `Font.enumerateFonts(false):Array` | Возвращает доступные в контексте встроенные и зарегистрированные шрифты. |
| `hasGlyphs(str:String):Boolean` | Проверяет каждое скалярное значение Unicode. Пустая строка даёт true, пропущенный глиф даёт false. Ширина строки при этом не вычисляется. |

## Хранение и выполнение

[Загрузчик библиотеки](../src/swf/timeline_library.cpp) открывает тег через [fvm_swf_font4_open](FVM_SWF_FONT4_OPEN.ru.md) и сохраняет управляемую копию. В каталоге одного фильма допускается до 16 шрифтов CFF и суммарно до 64 МиБ тел тегов. [Методы Font](../src/avm2/font.cpp) для проверки покрытия заново открывают копию, учитывают копирование и поиск символов в бюджете исполнения и освобождают нативный дескриптор до возврата. Управляемая запись сохраняется между кадрами при сборке мусора. Проверяйте всю надпись за один вызов, чтобы не открывать шрифт для каждой буквы.

Обычный TextField и статический текст SWF не используют эти записи CFF. Остаются системные шрифты, вложенные определения, импорт CFF между фильмами, полный FTE TextBlock/TextLine и сравнение с историческим плеером. Для контуров доступна [нативная раскладка](TEXT_LAYOUT.ru.md). См. [журнал ограничений](SWF_HOST_LIMITS.ru.md) и [описание DefineFont4 в формате SWF 10](https://www.flashrealtime.com/content/dam/Adobe/en/devnet/swf/pdf/swf_file_format_spec_v10.pdf#page=198).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_swf_font4_open` | function | [include/flashvm/swf_font4.h:34](../include/flashvm/swf_font4.h#L34) |
<!-- source-links:end -->
