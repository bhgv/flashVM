/* Copyright (c) 2026 bhgv
 * EN: Edit and draw a script-created TextField using native TextFormat and UTF-16 indices.
 * RU: Редактировать и рисовать скриптовый TextField с нативным TextFormat и индексами UTF-16.
 */
package demo
{
    import flash.display.InteractiveObject;
    import flash.display.GradientType;
    import flash.display.MovieClip;
    import flash.filters.BitmapFilterQuality;
    import flash.text.FontStyle;
    import flash.text.FontType;
    import flash.text.TextField;
    import flash.text.TextFieldAutoSize;
    import flash.text.TextFieldType;
    import flash.text.TextFormat;
    import flash.text.TextFormatAlign;
    import flash.utils.Endian;
    import flash.utils.getDefinitionByName;

    public class TextMovie extends MovieClip
    {
        /* EN: Exercise text edits, saved formatting, rendered glyphs and display identity.
         * RU: Проверить правки текста, сохранённый формат, глифы и идентичность узла. */
        public function TextMovie()
        {
            var field:TextField = new TextField();
            field.defaultTextFormat = new TextFormat("swf9-test", 16, 0x441133);
            field.text = "Hi";
            field.appendText("🙂");
            var replace:Function = field.replaceText;
            replace(0, 2, "A");
            trace("text|" + field.text + "|" + field.length + "|" + (field.textWidth > 0) +
                "|" + (field.textHeight > 0));
            var align:Class = getDefinitionByName("flash.text::TextFormatAlign") as Class;
            var styles:Class = getDefinitionByName("flash.text.FontStyle") as Class;
            var types:Class = getDefinitionByName("flash.text.FontType") as Class;
            var center:String = "CENTER";
            var unchanged:Boolean = false;
            try
            {
                align[center] = "left";
            }
            catch (error:ReferenceError)
            {
                unchanged = error.errorID == 1074;
            }
            trace("options|" + (align === TextFormatAlign && styles === FontStyle && types === FontType) +
                "|" + align.LEFT + "|" + align.CENTER + "|" + align.RIGHT + "|" + align.JUSTIFY +
                "|" + styles.BOLD + "|" + styles.BOLD_ITALIC + "|" + styles.ITALIC + "|" + styles.REGULAR +
                "|" + types.DEVICE + "|" + types.EMBEDDED + "|" + unchanged);
            trace("lookup|" + (getDefinitionByName("Math") === Math) +
                "|" + (getDefinitionByName("flash.display.GradientType") === GradientType) +
                "|" + (getDefinitionByName("flash.filters::BitmapFilterQuality") === BitmapFilterQuality) +
                "|" + (getDefinitionByName("flash.utils.Endian") === Endian));
            var format:TextFormat = new TextFormat(null, 15, 0x224466);
            format.align = align[center];
            field.setTextFormat(format, 0, field.length);
            trace("format|" + field.getTextFormat().size + "|" + field.getTextFormat().color +
                "|" + field.defaultTextFormat.size + "|" + field.getTextFormat().align);
            field.autoSize = TextFieldAutoSize.NONE;
            field.type = TextFieldType.INPUT;
            field.width = 52;
            field.height = 24;
            field.x = 3;
            field.y = 4;
            field.background = true;
            field.backgroundColor = 0xffeedd;
            addChild(field);
            stage.focus = field;
            trace("scene|" + (field is InteractiveObject) + "|" + (getChildAt(0) === field) +
                "|" + (stage.focus === field) + "|" + field.width + "|" + field.height);
        }
    }
}
