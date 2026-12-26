// Copyright (c) 2026 bhgv
// EN: Compare native logical widths and atom positions before/after justification.
// RU: Сравнить нативные логические ширины и позиции атомов до/после выравнивания.
package
{
    import flash.display.MovieClip;
    import flash.text.engine.ElementFormat;
    import flash.text.engine.FontDescription;
    import flash.text.engine.SpaceJustifier;
    import flash.text.engine.TextBlock;
    import flash.text.engine.TextElement;
    import flash.text.engine.TextLine;

    public class SpaceJustifierMovie extends MovieClip
    {
        public var source:TextElement; // EN: Rooted C API input. RU: Удерживаемый вход C API.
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
            checkRejected("A\nV", false);
            checkRejected("A V", true);
            sceneLine.y = 48;
            addChild(sceneLine);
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
