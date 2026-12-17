/* Copyright (c) 2026 bhgv
 * EN: Verify text preferences, raw text and UTF-16 style intervals.
 * RU: Сверить настройки текста, исходную строку и интервалы оформления UTF-16.
 */
package demo
{
    import flash.display.Sprite;
    import flash.text.TextField;
    import flash.text.TextRun;
    import flash.text.StyleSheet;

    public final class Player9TextOptionsMovie extends Sprite
    {
        public function Player9TextOptionsMovie()
        {
            var field:TextField = new TextField();
            trace("defaults", field.antiAliasType, field.gridFitType, field.sharpness, field.thickness,
                field.useRichTextClipboard);
            field.antiAliasType = "advanced";
            field.gridFitType = "subpixel";
            field.sharpness = 153.25;
            field.thickness = -48.5;
            field.useRichTextClipboard = true;
            trace("changed", field.antiAliasType, field.gridFitType, field.sharpness, field.thickness,
                field.useRichTextClipboard, new TextField().antiAliasType);
            field.antiAliasType = "bad";
            field.gridFitType = "bad";
            field.sharpness = 999;
            field.thickness = -999;
            trace("clamped", field.antiAliasType, field.gridFitType, field.sharpness, field.thickness);
            field.sharpness = NaN;
            field.thickness = NaN;
            trace("nan", isNaN(field.sharpness), isNaN(field.thickness));
            try
            {
                field.antiAliasType = null;
            }
            catch (error:TypeError)
            {
                trace("option error", error.errorID);
            }
            var native:Object = field;
            field.multiline = true;
            field.htmlText = "<b>A😀</b><i>BCD</i>";
            var runs:Array = native.getTextRuns(2, 5);
            var first:TextRun = runs[0] as TextRun;
            var second:TextRun = runs[1] as TextRun;
            trace("runs", runs.length, first.beginIndex, first.endIndex, first.textFormat.bold,
                second.beginIndex, second.endIndex, second.textFormat.italic);
            first.textFormat.bold = false;
            trace("independent", native.getTextRuns()[0].textFormat.bold, native.getTextRuns(3, 3).length);
            try
            {
                native.getTextRuns(4, 2);
            }
            catch (invalid:ArgumentError)
            {
                trace("range error", invalid.errorID);
            }
            field.text = "a\nb";
            field.displayAsPassword = true;
            trace("raw", native.getRawText().length, native.getRawText().charCodeAt(1));
            field.text = "";
            trace("empty", native.getTextRuns().length);
            field.displayAsPassword = false;
            var sheet:StyleSheet = new StyleSheet();
            sheet.parseCSS("span { color: #0000ff; } .em { color: #cc00aa; font-weight: bold; font-size: 24; }");
            field.styleSheet = sheet;
            field.htmlText = '<span class="em">A<span>B</span></span>C';
            var style:TextRun = native.getTextRuns(0, 1)[0] as TextRun;
            trace("sheet", field.styleSheet === sheet, field.text, style.textFormat.color,
                style.textFormat.bold, style.textFormat.size);
            trace("sheet scopes", field.getTextFormat(1, 2).color, field.getTextFormat(2, 3).bold);
            field.styleSheet = null;
            field.htmlText = '<span class="em">A</span>';
            trace("sheet detached", field.styleSheet === null, field.getTextFormat().bold);
            richText();
        }

        /* EN: Exercise the counted FlashRichText interchange and keep neighbouring formatting.
         * RU: Проверить обмен FlashRichText с сохранением оформления соседних символов. */
        private function richText():void
        {
            var source:TextField = new TextField();
            source.multiline = true;
            source.htmlText = '<font face="Arial" size="18" color="#ff0000"><b>A&amp;B</b><i>C</i></font><br>D';
            var read:Object = source;
            var markup:String = read.getXMLText(0, 4);
            var xml:XML = new XML(markup);
            trace("rich export", xml.localName(), xml.@version, xml.textformat.length(), xml.textformat[0].@font,
                xml.textformat[0].@color, xml.textformat[0].toString(), xml.textformat[1].@italic);
            trace("rich empty", read.getXMLText(1, 1));
            try
            {
                read.getXMLText(4, 1);
            }
            catch (range:ArgumentError)
            {
                trace("rich range", range.errorID);
            }
            var target:TextField = new TextField();
            target.htmlText = '<u>before</u><i>after</i>';
            var edit:Object = target;
            edit.insertXMLText(2, 7, markup);
            trace("rich inserted", target.text, target.getTextFormat(0, 1).underline,
                target.getTextFormat(2, 3).bold, target.getTextFormat(2, 3).color,
                target.getTextFormat(5, 6).italic, target.getTextFormat(6, 7).italic);
            try
            {
                edit.insertXMLText(0, 1, "<b>invalid</b>");
            }
            catch (invalid:Error)
            {
                trace("rich invalid", invalid.errorID, target.text);
            }
            edit.insertXMLText(0, 1, '<flashrichtext version="1"/>');
            trace("rich deletion", target.text);
        }
    }
}
