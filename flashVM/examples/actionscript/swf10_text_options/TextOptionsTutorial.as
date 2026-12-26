// Copyright (c) 2026 bhgv
// EN: Inspect text settings before selecting a face for a portable caption.
// RU: Проверить параметры перед выбором шрифта для переносимой подписи.
package
{
    import flash.display.MovieClip;
    import flash.text.engine.*;
    import flash.text.FontType;
    import flash.system.ApplicationDomain;
    import flash.utils.getDefinitionByName;


    // EN: Access through Object forces the VM to resolve each property.
    // RU: Доступ через Object заставляет VM разрешать каждое свойство.
    public final class TextOptionsTutorial extends MovieClip
    {
        // EN: Compare the two package names and read every SWF 10 option.
        // RU: Сравнить имена пакетов и прочитать все параметры SWF 10.
        public function TextOptionsTutorial()
        {
            super();
            var domain:ApplicationDomain = ApplicationDomain.currentDomain;
            var lookup:Object = getDefinitionByName("flash.text.engine::FontLookup");
            trace("class", lookup === FontLookup, domain.hasDefinition("flash.text.engine.FontLookup"),
                domain.hasDefinition("flash.text.FontLookup"));
            trace("face", lookup.EMBEDDED_CFF == FontType.EMBEDDED_CFF,
                "EMBEDDED_CFF" in lookup, lookup.hasOwnProperty("EMBEDDED_CFF"),
                lookup.propertyIsEnumerable("EMBEDDED_CFF"));
            // EN: A computed write must leave the class constant intact.
            // RU: Запись по вычисляемому ключу должна сохранить константу.
            var field:String = "EMBEDDED_CFF";
            try
            {
                lookup[field] = "device";
            }
            catch (error:ReferenceError)
            {
                trace("immutable", error.errorID, lookup[field]);
            }
            var lines:Object = LineJustification;
            trace("later", "ALL_BUT_MANDATORY_BREAK" in lines);
            var option:Object;
            option = BreakOpportunity;
            trace("BreakOpportunity", option.ALL, option.ANY, option.AUTO, option.NONE);
            option = CFFHinting;
            trace("CFFHinting", option.HORIZONTAL_STEM, option.NONE);
            option = DigitCase;
            trace("DigitCase", option.DEFAULT, option.LINING, option.OLD_STYLE);
            option = DigitWidth;
            trace("DigitWidth", option.DEFAULT, option.PROPORTIONAL, option.TABULAR);
            option = FontLookup;
            trace("FontLookup", option.DEVICE, option.EMBEDDED_CFF);
            option = FontPosture;
            trace("FontPosture", option.ITALIC, option.NORMAL);
            option = FontWeight;
            trace("FontWeight", option.BOLD, option.NORMAL);
            option = JustificationStyle;
            trace("JustificationStyle", option.PRIORITIZE_LEAST_ADJUSTMENT,
                option.PUSH_IN_KINSOKU, option.PUSH_OUT_ONLY);
            option = Kerning;
            trace("Kerning", option.AUTO, option.OFF, option.ON);
            option = LigatureLevel;
            trace("LigatureLevel", option.COMMON, option.EXOTIC, option.MINIMUM, option.NONE,
                option.UNCOMMON);
            option = LineJustification;
            trace("LineJustification", option.ALL_BUT_LAST, option.ALL_INCLUDING_LAST,
                option.UNJUSTIFIED);
            option = RenderingMode;
            trace("RenderingMode", option.CFF, option.NORMAL);
            option = TabAlignment;
            trace("TabAlignment", option.CENTER, option.DECIMAL, option.END, option.START);
            option = TextBaseline;
            trace("TextBaseline", option.ASCENT, option.DESCENT, option.IDEOGRAPHIC_BOTTOM,
                option.IDEOGRAPHIC_CENTER, option.IDEOGRAPHIC_TOP, option.ROMAN,
                option.USE_DOMINANT_BASELINE);
            option = TextLineCreationResult;
            trace("TextLineCreationResult", option.COMPLETE, option.EMERGENCY,
                option.INSUFFICIENT_WIDTH, option.SUCCESS);
            option = TextLineValidity;
            trace("TextLineValidity", option.INVALID, option.POSSIBLY_INVALID, option.STATIC,
                option.VALID);
            option = TextRotation;
            trace("TextRotation", option.AUTO, option.ROTATE_0, option.ROTATE_180,
                option.ROTATE_270, option.ROTATE_90);
            option = TypographicCase;
            trace("TypographicCase", option.CAPS, option.CAPS_AND_SMALL_CAPS, option.DEFAULT,
                option.LOWERCASE, option.SMALL_CAPS, option.TITLE, option.UPPERCASE);
        }
    }
}
