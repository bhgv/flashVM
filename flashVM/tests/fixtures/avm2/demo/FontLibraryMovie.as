/* Copyright (c) 2026 bhgv
 * EN: Export and register subset fonts from a separately loaded SWF 9 library.
 * RU: Экспортировать и зарегистрировать подмножества шрифтов из отдельного SWF 9.
 */
package demo
{
    import flash.display.MovieClip;
    import flash.text.Font;
    import flash.utils.getDefinitionByName;
    import flash.utils.getQualifiedClassName;
    import flash.utils.getQualifiedSuperclassName;

    public class FontLibraryMovie extends MovieClip
    {
        [Embed(source="../../geometry.ttf", fontName="zSeries", mimeType="application/x-font",
            embedAsCFF="false", unicodeRange="U+0041-0042,U+00C1,U+05D0")]
        private static var Regular:Class;

        [Embed(source="../../geometry_bold.ttf", fontName="ASeries", mimeType="application/x-font",
            fontWeight="bold", embedAsCFF="false", unicodeRange="U+0041")]
        private static var Bold:Class;

        /* EN: Exercise linked identities, counted coverage, read-only traits and registration.
         * RU: Проверить идентичность классов, покрытие символов, чтение свойств и регистрацию. */
        public function FontLibraryMovie()
        {
            var regular:Font = new Regular() as Font;
            var bold:Font = new Bold() as Font;
            var glyphs:Function = regular.hasGlyphs;
            var empty:Font = new Font();
            var untyped:* = regular;
            trace("font|" + regular.fontName + "|" + regular.fontStyle + "|" + regular.fontType +
                "|" + bold.fontName + "|" + bold.fontStyle);
            trace("glyphs|" + glyphs("ABÁא") + "|" + regular.hasGlyphs("A.") + "|" +
                regular.hasGlyphs("") + "|" + regular.hasGlyphs("😀") + "|" + bold.hasGlyphs("AB"));
            trace("base|" + (getDefinitionByName("flash.text.Font") === Font) +
                "|" + (getQualifiedClassName(regular) === getQualifiedClassName(Regular)) +
                "|" + (regular is Font) + "|" + (getQualifiedSuperclassName(empty) === "Object") +
                "|" + (empty.fontType === null) + "|" + empty.hasGlyphs(""));
            var readOnly:Boolean = false;
            var key:String = "fontName";
            try
            {
                untyped[key] = "changed";
            }
            catch (error:ReferenceError)
            {
                readOnly = error.errorID == 1074;
            }
            var invalid:Boolean = false;
            try
            {
                Font.registerFont(MovieClip);
            }
            catch (argument:ArgumentError)
            {
                invalid = argument.errorID == 1508;
            }
            trace("traits|" + readOnly + "|" + invalid + "|" + (key in regular) + "|" + untyped[key]);
            Font.registerFont(Bold);
            Font.registerFont(Regular);
            Font.registerFont(Bold);
            var fonts:Array = Font.enumerateFonts(false);
            trace("library|" + fonts.length + "|" + fonts[0].fontName + "|" + fonts[1].fontName);
        }
    }
}
