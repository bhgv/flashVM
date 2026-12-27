// Copyright (c) 2026 bhgv
// EN: Logical UTF-16 atom indices and visual positions in complete bidi lines.
// RU: Логические индексы UTF-16 и визуальные позиции атомов в полных bidi-строках.
package
{
    import flash.display.MovieClip;
    import flash.text.engine.ElementFormat;
    import flash.text.engine.FontDescription;
    import flash.text.engine.TextElement;
    import flash.text.engine.TextBlock;
    import flash.text.engine.TextLine;


    public final class BidiMovie extends MovieClip
    {
        public var bidiSource:TextElement; // EN: Host input / RU: Вход хоста.
        public var bidiScene:TextLine;     // EN: Rooted RTL line / RU: Удерживаемая RTL-строка.
        public var mixedLine:TextLine;     // EN: Mixed LTR/RTL line / RU: Смешанная строка.


        public function BidiMovie()
        {
            super();
            var format:ElementFormat = new ElementFormat(new FontDescription("FVM Device", "bold"), 20);
            var mixed:TextBlock = new TextBlock(new TextElement("A\u05d0\u05d1A", format));
            mixedLine = mixed.createTextLine(null, 100);
            trace("mixed", mixedLine.atomCount, mixedLine.rawTextLength, mixedLine.textWidth,
                mixedLine.getAtomBounds(0).x, mixedLine.getAtomBounds(1).x,
                mixedLine.getAtomBounds(2).x, mixedLine.getAtomBounds(3).x);
            trace("levels", mixedLine.getAtomBidiLevel(0), mixedLine.getAtomBidiLevel(1),
                mixedLine.getAtomBidiLevel(2), mixedLine.getAtomBidiLevel(3));
            trace("logical", mixedLine.getAtomTextBlockBeginIndex(1), mixedLine.getAtomTextBlockEndIndex(1),
                mixedLine.getAtomTextBlockBeginIndex(2), mixedLine.getAtomIndexAtCharIndex(2));
            // EN: A requested wrap is not admitted until full paragraph reuse exists.
            // RU: Перенос не допускается до переиспользования контекста полного абзаца.
            try
            {
                mixed.createTextLine(null, 12);
                trace("unexpected wrap");
            }
            catch (e:Error)
            {
                trace("wrap rejected", mixed.firstLine === mixedLine, mixedLine.validity);
            }

            bidiSource = new TextElement("\u05d0\u05d1", format);
            var rtl:TextBlock = new TextBlock(bidiSource);
            rtl.bidiLevel = 1;
            bidiScene = rtl.createTextLine(null, 100);
            bidiScene.x = 10;
            bidiScene.y = 80;
            addChild(bidiScene);
            trace("rtl", bidiScene.atomCount, bidiScene.textWidth, bidiScene.getAtomBounds(0).x,
                bidiScene.getAtomBounds(1).x, bidiScene.getAtomBidiLevel(0), bidiScene.getAtomBidiLevel(1));
            trace("word", bidiScene.getAtomWordBoundaryOnLeft(0), bidiScene.getAtomWordBoundaryOnLeft(1));
            trace("point", bidiScene.getAtomIndexAtPoint(16, 70), bidiScene.getAtomIndexAtPoint(28, 70),
                bidiScene.getAtomIndexAtPoint(34, 70));
            trace("complete", rtl.createTextLine(bidiScene, 100) === null, rtl.textLineCreationResult);
        }
    }
}
