// Copyright (c) 2026 bhgv
// EN: Compare native logical widths and atom positions before/after justification.
// RU: Сравнить нативные логические ширины и позиции атомов до/после выравнивания.
package
{
    import flash.display.MovieClip;
    import flash.text.engine.ElementFormat;
    import flash.text.engine.ContentElement;
    import flash.text.engine.GroupElement;
    import flash.text.engine.FontDescription;
    import flash.text.engine.SpaceJustifier;
    import flash.text.engine.TextBlock;
    import flash.text.engine.TextElement;
    import flash.text.engine.TextLine;

    public class SpaceJustifierMovie extends MovieClip
    {
        public var source:TextElement; // EN: Rooted C API input. RU: Удерживаемый вход C API.
        public var mixedSource:GroupElement; // EN: Mixed font/paint input. RU: Вход с разными шрифтами и красками.
        public var sceneLine:TextLine; // EN: Retained painted line. RU: Окрашенная строка сцены.


        // EN: Lay out identical text with both justification policies, and retain the first line.
        // RU: Скомпоновать одинаковый текст обеими политиками, сохранить первую строку.
        public function SpaceJustifierMovie()
        {
            super();
            var format:ElementFormat = new ElementFormat(new FontDescription("FVM Justify"), 40);
            format.kerning = "off";
            source = new TextElement("A V A V", format);
            var block:TextBlock = new TextBlock(source);
            block.textJustifier = new SpaceJustifier("en", "allButLast", false);
            sceneLine = block.createTextLine(null, 90);
            var last:TextLine = block.createTextLine(sceneLine, 90);
            trace("nonfinal", sceneLine.rawTextLength, sceneLine.textWidth,
                sceneLine.unjustifiedTextWidth, sceneLine.getAtomBounds(1).width,
                sceneLine.getAtomBounds(2).x, sceneLine.getAtomBounds(3).width);
            trace("last", last.rawTextLength, last.textWidth, last.unjustifiedTextWidth,
                last.getAtomBounds(2).x);
            var all:TextBlock = new TextBlock(new TextElement("A V A V", source.elementFormat));
            all.textJustifier = new SpaceJustifier("en", "allIncludingLast", false);
            var first:TextLine = all.createTextLine(null, 90);
            var finalLine:TextLine = all.createTextLine(first, 90);
            trace("all", finalLine.textWidth, finalLine.unjustifiedTextWidth,
                finalLine.getAtomBounds(1).width, finalLine.getAtomBounds(2).x);
            var un:TextBlock = new TextBlock(new TextElement("A V", source.elementFormat));
            var plain:TextLine = un.createTextLine(null, 90);
            trace("plain", plain.textWidth, plain.unjustifiedTextWidth, plain.getAtomBounds(2).x);
            var noGap:TextBlock = new TextBlock(new TextElement("AV", source.elementFormat));
            noGap.textJustifier = new SpaceJustifier("en", "allIncludingLast", false);
            var compact:TextLine = noGap.createTextLine(null, 90);
            trace("no gap", compact.textWidth, compact.unjustifiedTextWidth);
            checkRejected("A\tV", false);
            checkBreaks();
            checkMixed();
            checkRejected("A V", true);
            sceneLine.y = 48;
            addChild(sceneLine);
        }


        // EN: Distinguish an explicit line end from the end of the entire block.
        // RU: Различить обязательный конец строки и конец всего блока.
        private function checkBreaks():void
        {
            // EN: CRLF consumes two UTF-16 units but draws no glyph.
            // RU: CRLF поглощает две единицы UTF-16, не рисуя глиф.
            var block:TextBlock = new TextBlock(new TextElement("A V\r\nA V", source.elementFormat));
            block.textJustifier = new SpaceJustifier("en", "allButLast", false);
            var first:TextLine = block.createTextLine(null, 90);
            var last:TextLine = block.createTextLine(first, 90);
            trace("hard", first.rawTextLength, first.textWidth, first.unjustifiedTextWidth,
                first.getAtomBounds(2).x, last.textBlockBeginIndex, last.textWidth);
            // EN: The trailing separator belongs to the final content line.
            // RU: Конечный разделитель принадлежит последней содержательной строке.
            block.content = new TextElement("A V\n", source.elementFormat);
            first = block.createTextLine(null, 90);
            trace("terminal", first.rawTextLength, first.textWidth,
                block.createTextLine(first, 90) === null);
            // EN: The ALL policy expands even the final content line.
            // RU: Политика ALL растягивает даже последнюю строку с содержимым.
            block.textJustifier = new SpaceJustifier("en", "allIncludingLast", false);
            first = block.createTextLine(null, 90);
            trace("terminal all", first.rawTextLength, first.textWidth, first.unjustifiedTextWidth);
        }


        // EN: Measure an interword gap between two actual face/paint runs.
        // RU: Измерить межсловный интервал между двумя настоящими шрифтовыми участками.
        private function checkMixed():void
        {
            // EN: Give the second word half the font size and a separate color.
            // RU: Второе слово имеет вдвое меньший размер шрифта и отдельный цвет.
            var small:ElementFormat = new ElementFormat(new FontDescription("FVM Justify"), 20, 0x008800);
            small.kerning = "off";
            var elements:Vector.<ContentElement> = new Vector.<ContentElement>(2);
            elements[0] = new TextElement("A ", source.elementFormat);
            elements[1] = new TextElement("V", small);
            // EN: The group is retained for detached native geometry after GC.
            // RU: Группа сохраняется для независимой нативной геометрии после GC.
            mixedSource = new GroupElement(elements);
            var block:TextBlock = new TextBlock(mixedSource);
            block.textJustifier = new SpaceJustifier("en", "allIncludingLast", false);
            var line:TextLine = block.createTextLine(null, 90);
            // EN: Measured 24+12+12=48; extra width 42 makes the gap 54.
            // RU: Измерено 24+12+12=48; дополнительные 42 дают пробел 54.
            trace("mixed", line.rawTextLength, line.textWidth, line.unjustifiedTextWidth,
                line.getAtomBounds(1).width, line.getAtomBounds(2).x, line.getAtomBounds(2).width);
        }


        // EN: Check that the deliberately unsupported profile does not attach a new line.
        // RU: Проверить, что явно неподдерживаемый профиль не присоединяет новую строку.
        // text / текст; spacing enables unsupported letter expansion / включает межбуквенное растяжение.
        private function checkRejected(text:String, spacing:Boolean):void
        {
            var block:TextBlock = new TextBlock(new TextElement(text, source.elementFormat));
            block.textJustifier = new SpaceJustifier("en", "allIncludingLast", spacing);
            try
            {
                trace(block.createTextLine(null, 90));
            }
            catch (err:Error)
            {
                trace("rejected", block.firstLine === null, spacing);
            }
        }
    }
}
