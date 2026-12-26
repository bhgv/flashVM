# flash.text.FontType.EMBEDDED_CFF

[Русский](../ru/flash.text.FontType.EMBEDDED_CFF.md) · [API](../../../../flashVM/doc/AVM2_SWF10_FONT4.md)

`static const EMBEDDED_CFF:String = "embeddedCFF"`. From SWF 10, compare this constant with `face.fontType` to identify a DefineFont4 face. Check a caption with `face.hasGlyphs(text)`. Legacy TextField cannot render these faces.

[Tutorial](../../../../flashVM/examples/actionscript/swf10_font4/README.md)
