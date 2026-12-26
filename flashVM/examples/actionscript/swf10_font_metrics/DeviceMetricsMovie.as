// Copyright (c) 2026 bhgv
// EN: Query faces registered by a C host, not discovered on the operating system.
// RU: Запросить шрифты, зарегистрированные C-хостом, без поиска в системе.
package
{
    import flash.display.MovieClip;
    import flash.text.engine.ElementFormat;
    import flash.text.engine.FontDescription;
    import flash.text.engine.FontMetrics;
    import flash.text.engine.TextElement;
    import flash.text.engine.TextBlock;
    import flash.text.engine.TextLine;
    import flash.display.DisplayObjectContainer;
    import flash.utils.getQualifiedClassName;
    import flash.utils.getQualifiedSuperclassName;


    // EN: The companion test host installs regular and bold face slots.
    // RU: Тестовый хост устанавливает обычное и жирное начертания.
    public final class DeviceMetricsMovie extends MovieClip
    {
        public var lineSource:TextElement; // EN: Host layout input. RU: Вход раскладки хоста.

        // EN: Read exact style/size and check no fallback to another style.
        // RU: Прочитать точное начертание/размер и проверить отсутствие подстановки.
        public function DeviceMetricsMovie()
        {
            super();
            var format:ElementFormat = new ElementFormat(new FontDescription("FVM Device", "bold"), 20);
            var metrics:FontMetrics = format.getFontMetrics();
            trace("host", metrics.emBox.y, metrics.emBox.width, isNaN(metrics.subscriptScale));
            format.fontSize = 10;
            var smaller:FontMetrics = format.getFontMetrics();
            trace("size", smaller.emBox.y, smaller.emBox.width, metrics.emBox.width);
            // EN: A real managed leaf for the host to compose after GC.
            // RU: Реальный управляемый лист для компоновки хостом после сборки мусора.
            var lineFormat:ElementFormat = new ElementFormat(new FontDescription("FVM Device", "bold"),
                20, 0x123456, 0.75);
            lineSource = new TextElement("A\uD83D\uDFE5\r\n\u0411\tA", lineFormat);
            trace("line source", lineSource.text.length, lineSource.elementFormat.locked);
            checkLines();
            try
            {
                var absent:ElementFormat = new ElementFormat(new FontDescription("FVM Device", "normal", "italic"));
                absent.getFontMetrics();
            }
            catch (missing:Error)
            {
                trace("style absent", missing.errorID);
            }
        }

        // EN: Compose, inspect, invalidate, release and recompose actual scene nodes.
        // RU: Скомпоновать, проверить, инвалидировать, освободить и пересоздать узлы сцены.
        private function checkLines():void
        {
            var block:TextBlock = new TextBlock(lineSource);
            var first:TextLine = block.createTextLine(null, 100);
            var second:TextLine = block.createTextLine(first, 100);
            trace("type", getQualifiedClassName(first), getQualifiedSuperclassName(first),
                first is DisplayObjectContainer, TextLine.MAX_LINE_WIDTH);
            trace("first", first.textBlockBeginIndex, first.rawTextLength, first.specifiedWidth,
                first.textWidth, first.ascent, first.descent, first.textHeight, first.hasTabs);
            trace("second", second.textBlockBeginIndex, second.rawTextLength, second.textWidth, second.hasTabs,
                second.hasGraphicElement, block.createTextLine(second, 100) === null, block.textLineCreationResult);
            trace("chain", block.firstLine === first, block.lastLine === second, first.nextLine === second,
                second.previousLine === first, first.textBlock === block, block.getTextLineAtCharIndex(2) === first,
                block.getTextLineAtCharIndex(7) === second, block.firstInvalidLine === null);
            trace("narrow", block.createTextLine(null, 5) === null, block.textLineCreationResult,
                block.firstLine === first, first.validity);
            try { block.createTextLine(null, 100, 1); }
            catch (e:Error) { trace("offset", block.firstLine === first); }
            try { block.releaseLines(second, first); }
            catch (bad:ArgumentError) { trace("range", first.nextLine === second); }
            block.releaseLines(second, second);
            trace("release", block.lastLine === first, first.nextLine === null,
                second.textBlock === null, second.previousLine === null, second.validity);
            second = block.createTextLine(first, 100);
            lineSource.replaceText(0, 1, "A");
            trace("invalid", first.validity, second.validity, block.firstInvalidLine === first,
                block.getTextLineAtCharIndex(0) === null);
            var forced:TextLine = block.createTextLine(null, 5, 0, true);
            trace("forced", forced.rawTextLength, forced.textWidth, block.textLineCreationResult,
                first.textBlock === null, second.textBlock === null);
            first = block.createTextLine(null, 100);
            second = block.createTextLine(first, 100);
            first.userData = {check: 73};
            block.releaseLineCreationData();
            trace("recreated", first.validity, second.validity, first.userData.check, block.firstInvalidLine === null);
            first.x = 10;
            first.y = 30;
            addChild(first);
        }
    }
}
