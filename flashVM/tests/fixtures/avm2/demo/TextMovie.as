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
    import flash.text.TextLineMetrics;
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
            checkLines();
        }


        /* EN: Check line delimiters, UTF-16 indices, wrapping and bound method dispatch.
         * RU: Проверить разделители строк, индексы UTF-16, переносы и связанные методы. */
        private function checkLines():void
        {
            var lines:TextField = new TextField();
            lines.defaultTextFormat = new TextFormat("swf9-test", 16);
            lines.multiline = true;
            lines.text = "A🙂\rβ\nC";
            var read:Function = lines.getLineText;
            trace("lines|" + lines.numLines + "|" + lines.getLineLength(0) + "|" + lines.getLineOffset(1) +
                "|" + lines.getLineOffset(2) + "|" + read.length + "|" + (read(0) === "A🙂\r") + "|" + (read(2) === "C"));
            trace("line indices|" + lines.getLineIndexOfChar(2) + "|" + lines.getLineIndexOfChar(3) +
                "|" + lines.getLineIndexOfChar(4) + "|" + lines.getLineIndexOfChar(7));
            trace("paragraphs|" + lines.getFirstCharInParagraph(2) + "|" + lines.getFirstCharInParagraph(3) +
                "|" + lines.getFirstCharInParagraph(4) + "|" + lines.getFirstCharInParagraph(7) +
                "|" + lines.getParagraphLength(2) + "|" + lines.getParagraphLength(4) +
                "|" + lines.getParagraphLength(7) + "|" + lines.getParagraphLength(8));
            lines.displayAsPassword = true;
            trace("masked line|" + lines.getLineOffset(1) + "|" + (read(0) === "A🙂\r"));
            try
            {
                lines.getLineOffset(-1);
            }
            catch (err:RangeError)
            {
                trace("line range|" + err.errorID);
            }
            var original:String = read(0);
            lines.displayAsPassword = false;
            lines.width = 42;
            lines.wordWrap = true;
            lines.text = "alpha beta gamma delta";
            var joined:String = "";
            for (var i:int = 0; i < lines.numLines; ++i)
            {
                joined += lines.getLineText(i);
            }
            trace("wrapped lines|" + (lines.numLines > 1) + "|" + (lines.getLineOffset(1) > 0) +
                "|" + (joined === lines.text) + "|" + (original === "A🙂\r"));
            lines.wordWrap = false;
            lines.width = 100;
            lines.defaultTextFormat = new TextFormat("swf9-test", 16, null, null, null, null,
                null, null, "right", 3, 5, 0, 4);
            lines.text = "AAAA\rA";
            var first:TextLineMetrics = lines.getLineMetrics(0);
            var second:TextLineMetrics = lines.getLineMetrics(1);
            var hit:Function = lines.getLineIndexAtPoint;
            trace("line metrics|" + (first.width > second.width) + "|" + (first.x < second.x) +
                "|" + (Math.abs(first.ascent + first.descent + first.leading - first.height) < 0.001) +
                "|" + (Math.abs(first.leading - 4) < 0.001));
            trace("line hit|" + hit.length + "|" + hit(first.x + 0.5, 2 + first.height / 2) +
                "|" + hit(second.x + 0.5, 2 + first.height + second.height / 2) +
                "|" + hit(3, 3) + "|" + hit(3, 80) + "|" + hit(0, 3) + "|" + hit(NaN, 3));
            lines.height = second.height + 4;
            lines.scrollV = 2;
            trace("scrolled line|" + hit(3, 3));
            first.x = -100;
            trace("metrics snapshot|" + (lines.getLineMetrics(0).x > 0));
            try
            {
                lines.getLineMetrics(2);
            }
            catch (err:RangeError)
            {
                trace("metrics range|" + err.errorID);
            }
            var markup:TextField = new TextField();
            markup.htmlText = "<p>A</p><br><li>B</li>";
            trace("single-line markup|" + (markup.text === "AB") + "|" + markup.getParagraphLength(0));
            markup.multiline = true;
            markup.htmlText = "<p>A</p><li>B</li>";
            trace("multiline markup|" + (markup.text === "A\rB\r") + "|" +
                markup.getFirstCharInParagraph(2) + "|" + markup.getParagraphLength(4));
        }
    }
}
