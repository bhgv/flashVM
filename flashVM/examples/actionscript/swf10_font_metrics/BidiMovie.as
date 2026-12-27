// Copyright (c) 2026 bhgv
// EN: Logical UTF-16 atom indices and visual positions in paragraph-context bidi lines.
// RU: Логические индексы UTF-16 и визуальные позиции атомов в bidi-строках с контекстом абзаца.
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
            checkWrapped(format);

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


        // EN: The hyphen at the beginning of a wrapped line inherits the
        // preceding paragraph's RTL context, not a freshly started LTR suffix.
        // RU: Дефис в начале перенесённой строки наследует RTL-контекст
        // предыдущего текста абзаца, а не новый отдельный LTR-остаток.
        private function checkWrapped(format:ElementFormat):void
        {
            var block:TextBlock = new TextBlock(new TextElement("A\u05d0-\u05d1A", format));
            var first:TextLine = block.createTextLine(null, 24);
            var second:TextLine = block.createTextLine(first, 36);
            trace("wrapped context", first.rawTextLength, second.textBlockBeginIndex,
                second.rawTextLength, second.getAtomBidiLevel(0), second.getAtomBidiLevel(1),
                second.getAtomBidiLevel(2), second.getAtomBounds(0).x,
                second.getAtomBounds(1).x, second.getAtomBounds(2).x,
                second.getAtomIndexAtCharIndex(2), first.nextLine === second);
            var paragraphs:TextBlock = new TextBlock(new TextElement("\u05d0\u05d1\r\n\u05d0\u05d1", format));
            paragraphs.bidiLevel = 1;
            var a:TextLine = paragraphs.createTextLine(null, 100);
            var b:TextLine = paragraphs.createTextLine(a, 100);
            trace("paragraphs", a.rawTextLength, a.atomCount, b.textBlockBeginIndex,
                b.rawTextLength, b.getAtomBidiLevel(0), b.getAtomBounds(0).x,
                b.getAtomIndexAtCharIndex(4), a.getAtomIndexAtCharIndex(2));
        }
    }
}
