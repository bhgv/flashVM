# flash.text.FontType.EMBEDDED_CFF

[English](../en/flash.text.FontType.EMBEDDED_CFF.md) · [API](../../../../flashVM/doc/AVM2_SWF10_FONT4.ru.md)

`static const EMBEDDED_CFF:String = "embeddedCFF"`. Начиная с SWF 10 сравните константу с `face.fontType`, чтобы распознать шрифт DefineFont4. Проверьте надпись через `face.hasGlyphs(text)`. Обычный TextField эти шрифты не рисует.

[Урок](../../../../flashVM/examples/actionscript/swf10_font4/README.ru.md)
