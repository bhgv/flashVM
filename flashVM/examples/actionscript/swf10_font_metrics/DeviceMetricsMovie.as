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
    import flash.text.engine.ContentElement;
    import flash.text.engine.GroupElement;
    import flash.text.engine.TextBlock;
    import flash.text.engine.TabStop;
    import flash.text.engine.TextLine;
    import flash.display.DisplayObjectContainer;
    import flash.display.Sprite;
    import flash.geom.Point;
    import flash.geom.Rectangle;
    import flash.text.engine.TextLineValidity;
    import flash.utils.getQualifiedClassName;
    import flash.utils.getQualifiedSuperclassName;


    // EN: The companion test host installs regular and bold face slots.
    // RU: Тестовый хост устанавливает обычное и жирное начертания.
    public final class DeviceMetricsMovie extends MovieClip
    {
        public var paintSource:GroupElement; // EN: Mixed-paint source. RU: Источник разных красок.
        public var staticScene:TextLine; // EN: Frozen scene sample. RU: Неподвижный образец сцены.
        public var mixedSource:GroupElement; // EN: Mixed-size shared-paint text. RU: Текст разных размеров с общей краской.
        public var groupSource:GroupElement; // EN: Rooted nested text tree. RU: Удерживаемое вложенное дерево.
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
            checkAtoms(first, second);
            checkValidity(block, first, second);
            trace("narrow", block.createTextLine(null, 5) === null, block.textLineCreationResult,
                block.firstLine === first, first.validity);
            second = block.createTextLine(first, 100, 6);
            trace("offset", second.textWidth, second.getAtomBounds(2).x, block.firstLine === first);
            try { block.releaseLines(second, first); }
            catch (bad:ArgumentError) { trace("range", first.nextLine === second); }
            block.releaseLines(second, second);
            trace("release", block.lastLine === first, first.nextLine === null,
                second.textBlock === null, second.previousLine === null, second.validity);
            second.validity = TextLineValidity.STATIC;
            trace("detached static", second.validity, second.textBlock === null);
            second = block.createTextLine(first, 100);
            lineSource.replaceText(0, 1, "A");
            trace("invalid", first.validity, second.validity, block.firstInvalidLine === first,
                block.getTextLineAtCharIndex(0) === null);
            try
            {
                first.validity = TextLineValidity.VALID;
            }
            catch (restore:ArgumentError)
            {
                trace("runtime invalid", first.validity);
            }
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
            checkSceneAtoms(first);
            checkStatic();
            checkGroupedSource();
            checkMixedFaces();
            checkMixedPaint();
            checkStartTabs();
        }


        // EN: Inspect logical advances, UTF-16 clusters, word boundaries and range errors.
        // RU: Проверить логическое продвижение, кластеры UTF-16, границы слов и ошибки диапазона.
        private function checkAtoms(first:TextLine, second:TextLine):void
        {
            var box:Rectangle = first.getAtomBounds(1);
            var tab:Rectangle = second.getAtomBounds(1);
            trace("atoms", first.atomCount, second.atomCount, box.x, box.y, box.width, box.height,
                tab.x, tab.width, first.getAtomCenter(1));
            trace("indices", first.getAtomTextBlockBeginIndex(0), first.getAtomTextBlockEndIndex(0),
                first.getAtomTextBlockBeginIndex(1), first.getAtomTextBlockEndIndex(1),
                first.getAtomIndexAtCharIndex(0), first.getAtomIndexAtCharIndex(1),
                first.getAtomIndexAtCharIndex(2), first.getAtomIndexAtCharIndex(3),
                first.getAtomIndexAtCharIndex(4), second.getAtomIndexAtCharIndex(6));
            trace("cluster", second.getAtomTextBlockBeginIndex(1), second.getAtomTextBlockEndIndex(1),
                first.getAtomBidiLevel(0), first.getAtomTextRotation(0), first.getAtomGraphic(0) === null,
                first.getAtomWordBoundaryOnLeft(0), second.getAtomWordBoundaryOnLeft(2));
            try
            {
                first.getAtomBounds(first.atomCount);
            }
            catch (bad:RangeError)
            {
                trace("atom range", first.atomCount);
            }
            var wrapped:TextBlock = new TextBlock(new TextElement("AAAA", lineSource.elementFormat));
            var a:TextLine = wrapped.createTextLine(null, 12);
            var b:TextLine = wrapped.createTextLine(a, 12);
            trace("word context", a.getAtomWordBoundaryOnLeft(0), b.getAtomWordBoundaryOnLeft(0),
                b.getAtomTextBlockBeginIndex(0));
            var combining:TextBlock = new TextBlock(new TextElement("A\u0301A", lineSource.elementFormat));
            var c:TextLine = combining.createTextLine();
            trace("grapheme", c.atomCount, c.getAtomTextBlockBeginIndex(0), c.getAtomTextBlockEndIndex(0),
                c.getAtomIndexAtCharIndex(1));
            var blank:TextBlock = new TextBlock(new TextElement("\nA", lineSource.elementFormat));
            var empty:TextLine = blank.createTextLine();
            var nonempty:TextLine = blank.createTextLine(empty);
            trace("blank", empty.atomCount, empty.rawTextLength, empty.getAtomIndexAtCharIndex(0),
                nonempty.atomCount, nonempty.getAtomTextBlockBeginIndex(0));
            // EN: Compose the rest of the same word; width changes must not create word boundaries.
            // RU: Скомпоновать остаток того же слова; ширина не должна создавать границы слов.
            checkBoundaries(first.textBlock, wrapped, b, combining, blank);

        }


        // EN: Navigate full-source positions with real line coverage; do not split surrogate pairs or CRLF.
        // RU: Перемещаться по полному тексту с реальным покрытием строк; не разделять суррогаты и CRLF.
        private function checkBoundaries(block:TextBlock, wrapped:TextBlock, b:TextLine,
            combining:TextBlock, blank:TextBlock):void
        {
            // EN: Strict next/previous positions in the original UTF-16 block, including endpoints.
            // RU: Строгие следующие/предыдущие позиции исходного UTF-16, включая концы.
            trace("atom nav", block.findNextAtomBoundary(2), block.findNextAtomBoundary(3),
                block.findPreviousAtomBoundary(4), block.findPreviousAtomBoundary(5),
                block.findNextAtomBoundary(7), block.findPreviousAtomBoundary(8),
                block.findNextAtomBoundary(8), block.findPreviousAtomBoundary(0));
            // EN: A partially composed word cannot return a boundary in uncomposed text.
            // RU: Частично скомпонованное слово не возвращает границу в некомпонованном тексте.
            try
            {
                trace(wrapped.findNextWordBoundary(0));
            }
            catch (gap:Error)
            {
                trace("word gap");
            }
            // EN: Finish the word at the same width, not changing its text or format.
            // RU: Закончить слово с той же шириной, не меняя текст/формат.
            var c:TextLine = wrapped.createTextLine(b, 12);
            var d:TextLine = wrapped.createTextLine(c, 12);
            trace("word nav", wrapped.findNextWordBoundary(0), wrapped.findPreviousWordBoundary(4),
                wrapped.findNextWordBoundary(4), wrapped.findPreviousWordBoundary(0),
                d.textBlockBeginIndex);
            // EN: Combining acute accent stays in one atom; newline-only line has logical edges.
            // RU: Акут остаётся в одном атоме; у строки из перевода есть логические края.
            trace("combined nav", combining.findNextAtomBoundary(0),
                combining.findPreviousAtomBoundary(2), combining.findNextAtomBoundary(1),
                blank.findNextAtomBoundary(0), blank.findPreviousAtomBoundary(1));
            // EN: Out-of-range positions fail with RangeError, not an ordinary absence.
            // RU: Позиции вне диапазона дают RangeError, а не обычное отсутствие.
            try
            {
                trace(block.findPreviousWordBoundary(9));
            }
            catch (range:RangeError)
            {
                trace("boundary range");
            }
            // EN: Mark the first line invalid by an application label and restore it afterwards.
            // RU: Пометить первую строку недействительной меткой приложения, затем восстановить.
            block.firstLine.validity = "nav-pending";
            try
            {
                trace(block.findNextAtomBoundary(1));
            }
            catch (invalid:Error)
            {
                trace("boundary invalid");
            }
            block.firstLine.validity = TextLineValidity.VALID;
            trace("boundary restored", block.findNextAtomBoundary(1),
                "findNextAtomBoundary" in block, "findPreviousWordBoundary" in block);
        }


        // EN: An application label is reversible; runtime invalidation is not.
        // RU: Пользовательская метка обратима; нативная инвалидизация — нет.
        private function checkValidity(block:TextBlock, first:TextLine, second:TextLine):void
        {
            first.validity = "layout-pending";
            trace("pending", first.validity, block.firstInvalidLine === first, first.atomCount,
                second.validity);
            try
            {
                block.createTextLine(second);
            }
            catch (bad:ArgumentError)
            {
                trace("prefix", block.lastLine === second);
            }
            first.validity = TextLineValidity.VALID;
            trace("restored", block.firstInvalidLine === null);
            try
            {
                first.validity = TextLineValidity.POSSIBLY_INVALID;
            }
            catch (forbidden:ArgumentError)
            {
                trace("cannot set possible", first.validity);
            }
        }


        // EN: Query the real Stage point through flat, scaled and spatial transforms.
        // RU: Запросить реальную точку сцены через плоское, масштабное и пространственное преобразования.
        private function checkSceneAtoms(first:TextLine):void
        {
            trace("point", first.getAtomIndexAtPoint(15, 22), first.getAtomIndexAtPoint(27, 25),
                first.getAtomIndexAtPoint(34, 22), first.getAtomIndexAtPoint(15, 50));
            first.scaleX = 2;
            trace("scaled", first.getAtomIndexAtPoint(35, 22));
            first.scaleX = 1;
            var marker:Sprite = new Sprite();
            first.addChild(marker);
            trace("child", first.numChildren, first.getChildAt(0) === marker,
                first.removeChild(marker) === marker, first.numChildren);
            first.rotationY = 25;
            var point:Point = first.localToGlobal(new Point(18, -8));
            trace("projected", first.getAtomIndexAtPoint(point.x, point.y));
            first.rotationY = 0;
        }


        // EN: Share one locked format across nested groups; shape across the leaf boundary.
        // RU: Общий заблокированный формат вложенных групп; шейпинг через границу листьев.
        private function checkGroupedSource():void
        {
            // EN: Keep the base letter and combining mark in separate content records.
            // RU: Основную букву и комбинируемый знак хранить в отдельных записях содержимого.
            var format:ElementFormat = lineSource.elementFormat;
            var base:TextElement = new TextElement("A", format);
            var accent:TextElement = new TextElement("\u0301", format);
            var last:TextElement = new TextElement("A", format);
            var innerItems:Vector.<ContentElement> = new Vector.<ContentElement>(2);
            innerItems[0] = base;
            innerItems[1] = accent;
            var inner:GroupElement = new GroupElement(innerItems);
            var outerItems:Vector.<ContentElement> = new Vector.<ContentElement>(2);
            outerItems[0] = inner;
            outerItems[1] = last;
            groupSource = new GroupElement(outerItems);
            // EN: Composition returns a native line for the full nested text, without changing authorship.
            // RU: Компоновка создаёт нативную строку всего вложенного текста, не меняя владельцев.
            var block:TextBlock = new TextBlock(groupSource);
            var line:TextLine = block.createTextLine();
            trace("group layout", groupSource.text.length, line.rawTextLength, line.atomCount,
                line.getAtomTextBlockEndIndex(0), last.textBlockBeginIndex,
                block.findNextWordBoundary(0), block.getTextLineAtCharIndex(2) === line,
                accent.groupElement === inner);
            // EN: Editing a descendant invalidates the block through its original content links.
            // RU: Правка потомка инвалидирует блок через исходные связи содержимого.
            last.replaceText(0, 1, "A");
            trace("group invalid", line.validity, block.firstInvalidLine === line);
            var different:ElementFormat = format.clone();
            different.locale = "fr";
            last.elementFormat = different;
            // EN: A mixed shaping locale is still explicitly rejected.
            // RU: Различающаяся локаль шейпинга пока явно отклоняется.
            try
            {
                trace(block.createTextLine());
            }
            catch (mixed:Error)
            {
                trace("group policy rejected", block.firstLine === line, line.validity);
            }
            // EN: Restore the shared style and replace the old snapshot, keeping the tree intact.
            // RU: Восстановить общий стиль, заменить снимок, не меняя дерево.
            last.elementFormat = format;
            var next:TextLine = block.createTextLine();
            trace("group restored", next !== line, next.atomCount, next.validity,
                line.textBlock === null, base.groupElement === inner);
        }


        // EN: Different actual face sizes use one variable-height line and shared word boundaries.
        // RU: Разные реальные размеры шрифтов используют общую строку переменной высоты и границы слов.
        private function checkMixedFaces():void
        {
            // EN: Clone a locked style and change only font size, keeping shared paint and shaping policy.
            // RU: Клонировать заблокированный стиль и изменить размер, сохранив краску и шейпинг.
            var big:ElementFormat = lineSource.elementFormat;
            var small:ElementFormat = big.clone();
            small.fontSize = 10;
            small.fontDescription = new FontDescription("FVM Device", "normal");
            var items:Vector.<ContentElement> = new Vector.<ContentElement>(2);
            items[0] = new TextElement("A", big);
            var smallerLeaf:TextElement = new TextElement("A", small);
            items[1] = smallerLeaf;
            mixedSource = new GroupElement(items);
            var block:TextBlock = new TextBlock(mixedSource);
            var line:TextLine = block.createTextLine();
            // EN: At 20 and 10 pixels the logical advances are 12 and 6; the big face sets height.
            // RU: При 20 и 10 пикселях продвижения 12 и 6; большой шрифт задаёт высоту.
            trace("mixed faces", line.atomCount, line.textWidth, line.ascent, line.descent,
                line.getAtomBounds(0).width, line.getAtomBounds(1).x, line.getAtomBounds(1).width,
                block.findNextWordBoundary(0));
            // EN: Rewrap into separate lines; the second line must use the small font's own metrics.
            // RU: Перенести на отдельные строки; вторая должна использовать метрики малого шрифта.
            var first:TextLine = block.createTextLine(null, 12);
            var second:TextLine = block.createTextLine(first, 12);
            trace("mixed wrap", first.rawTextLength, first.textWidth, first.ascent,
                second.rawTextLength, second.textWidth, second.ascent, block.findNextWordBoundary(0));
            // EN: A different face inside a combining grapheme is not an allowed span edge.
            // RU: Другой шрифт внутри составной графемы не является допустимой границей участка.
            var badItems:Vector.<ContentElement> = new Vector.<ContentElement>(2);
            badItems[0] = new TextElement("A", big);
            badItems[1] = new TextElement("\u0301", small);
            var badBlock:TextBlock = new TextBlock(new GroupElement(badItems));
            try
            {
                trace(badBlock.createTextLine());
            }
            catch (bad:Error)
            {
                trace("mixed grapheme rejected", badBlock.firstLine === null);
            }
            // EN: An unregistered exact face must fail instead of substituting either registered face.
            // RU: Незарегистрированное начертание должно дать отказ, а не подстановку другого.
            var missing:ElementFormat = small.clone();
            missing.fontDescription = new FontDescription("FVM Device", "normal", "italic");
            smallerLeaf.elementFormat = missing;
            try
            {
                trace(block.createTextLine());
            }
            catch (absent:Error)
            {
                trace("mixed face missing", block.firstLine === first, first.validity);
            }
            smallerLeaf.elementFormat = small;
            block.createTextLine();
        }


        // EN: Compose distinct colors and opacity, preserving geometry and per-line wrapping.
        // RU: Скомпоновать разные цвета и прозрачность, сохраняя геометрию и перенос строк.
        private function checkMixedPaint():void
        {
            var red:ElementFormat = lineSource.elementFormat.clone();
            red.color = 0xff0000;
            red.alpha = 1;
            var green:ElementFormat = red.clone();
            green.color = 0x00ff00;
            green.alpha = 0.5;
            var items:Vector.<ContentElement> = new Vector.<ContentElement>(2);
            items[0] = new TextElement("A", red);
            items[1] = new TextElement("A", green);
            paintSource = new GroupElement(items);
            var block:TextBlock = new TextBlock(paintSource);
            var line:TextLine = block.createTextLine();
            trace("paint atoms", line.atomCount, line.textWidth, line.getAtomBounds(1).x,
                block.findNextWordBoundary(0));
            // EN: Retain the scene snapshot even after replacement of the block's line chain.
            // RU: Сохранить снимок сцены даже после замены цепочки строк блока.
            line.x = 10;
            line.y = 56;
            addChild(line);
            var first:TextLine = block.createTextLine(null, 12);
            var second:TextLine = block.createTextLine(first, 12);
            trace("paint wrap", first.rawTextLength, second.textBlockBeginIndex, second.textWidth,
                line.textBlock === null);
            // EN: Reject a color transition within one combining grapheme.
            // RU: Отклонить смену цвета внутри одной комбинируемой графемы.
            var badItems:Vector.<ContentElement> = new Vector.<ContentElement>(2);
            badItems[0] = new TextElement("A", red);
            badItems[1] = new TextElement("\u0301", green);
            var badBlock:TextBlock = new TextBlock(new GroupElement(badItems));
            try
            {
                trace(badBlock.createTextLine());
            }
            catch (bad:Error)
            {
                trace("paint grapheme rejected", badBlock.firstLine === null);
            }
        }

        // EN: Compare START, CENTER, DECIMAL and END on the copied tab grid.
        // RU: Сравнить START, CENTER, DECIMAL и END на копии сетки.
        private function checkStartTabs():void
        {
            var tabs:Vector.<TabStop> = new Vector.<TabStop>(2);
            tabs[0] = new TabStop("start", 20);
            tabs[1] = new TabStop("start", 50);
            var block:TextBlock = new TextBlock(new TextElement("A\tA\tA\tA", lineSource.elementFormat), tabs);
            tabs[0].position = 25;
            var line:TextLine = block.createTextLine();
            trace("start tabs", line.atomCount, line.textWidth, line.hasTabs,
                line.getAtomBounds(2).x, line.getAtomBounds(4).x, line.getAtomBounds(6).x);
            line = block.createTextLine(null, 100, 6);
            trace("offset tabs", line.getAtomBounds(2).x, line.getAtomBounds(6).x);
            tabs[0].alignment = "center";
            tabs[1].alignment = "decimal";
            tabs[1].decimalAlignmentToken = "A";
            block.tabStops = tabs;
            line = block.createTextLine();
            trace("aligned tabs", line.getAtomBounds(2).x, line.getAtomBounds(4).x, line.textWidth);
            tabs[0].alignment = "end";
            block.tabStops = tabs;
            line = block.createTextLine();
            trace("end tabs", line.getAtomBounds(2).x, line.getAtomBounds(4).x, line.textWidth);
        }

        // EN: Freeze a real outline, not only a label; scene ownership survives GC.
        // RU: Зафиксировать реальный контур, не только метку; владение сцены переживает GC.
        private function checkStatic():void
        {
            var block:TextBlock = new TextBlock(new TextElement("AA", lineSource.elementFormat));
            staticScene = block.createTextLine(null, 12);
            var next:TextLine = block.createTextLine(staticScene, 12);
            staticScene.validity = TextLineValidity.STATIC;
            trace("static", staticScene.validity, staticScene.textBlock === null,
                staticScene.nextLine === null, block.firstLine === next,
                next.previousLine === null, next.validity, block.firstInvalidLine === next);
            try
            {
                trace(staticScene.atomCount);
            }
            catch (noData:Error)
            {
                trace("static count rejected");
            }
            try
            {
                staticScene.getAtomBounds(0);
            }
            catch (noAtom:Error)
            {
                trace("static atom rejected");
            }
            try
            {
                staticScene.validity = TextLineValidity.VALID;
            }
            catch (immutable:ArgumentError)
            {
                trace("static immutable", staticScene.validity);
            }
            staticScene.x = 40;
            staticScene.y = 30;
            addChild(staticScene);
        }
    }
}
