// Copyright (c) 2026 bhgv
// EN: Prepare a paragraph, edit its live content and isolate layout settings.
// RU: Подготовить абзац, редактировать живое содержимое и изолировать настройки.
package
{
    import flash.display.MovieClip;
    import flash.text.engine.ContentElement;
    import flash.text.engine.TextElement;
    import flash.text.engine.GraphicElement;
    import flash.text.engine.GroupElement;
    import flash.text.engine.TextBlock;
    import flash.text.engine.TabStop;
    import flash.text.engine.TextJustifier;
    import flash.text.engine.SpaceJustifier;
    import flash.text.engine.EastAsianJustifier;
    import flash.text.engine.FontDescription;
    import flash.text.engine.ElementFormat;
    import flash.utils.getQualifiedClassName;
    import flash.utils.getQualifiedSuperclassName;

    public final class TextBlockMovie extends MovieClip
    {
        // EN: Exercise the configuration before creating any TextLine.
        // RU: Проверить настройки до создания TextLine.
        public function TextBlockMovie()
        {
            super();
            var head:TextElement = new TextElement("A\uD83D\uDE00");
            var tail:TextElement = new TextElement("tail");
            var picture:GraphicElement = new GraphicElement();
            var items:Vector.<ContentElement> = new Vector.<ContentElement>();
            items.push(head, picture, tail);
            var group:GroupElement = new GroupElement(items);
            var inner:GroupElement = group.groupElements(1, 3);

            // EN: Constructor takes snapshots, not aliases of editable layout settings.
            // RU: Конструктор принимает снимки, а не ссылки на изменяемые настройки.
            var tabs:Vector.<TabStop> = new Vector.<TabStop>();
            var tab:TabStop = new TabStop("decimal", 40, ".");
            tabs.push(new TabStop("start", 12), tab);
            var justify:SpaceJustifier = new SpaceJustifier("ru", "allButLast", true);
            var font:FontDescription = new FontDescription();
            var block:TextBlock = new TextBlock(group, tabs, justify, "rotate90", "roman", 1, false, font, 18);
            trace("class", getQualifiedClassName(block), block.constructor === TextBlock,
                getQualifiedSuperclassName(justify), justify is TextJustifier);
            trace("settings", block.lineRotation, block.baselineZero, block.bidiLevel,
                block.applyNonLinearFontScaling, block.baselineFontSize, block.baselineFontDescription === font);
            trace("owner", group.textBlock === block, inner.textBlock === block, tail.textBlock === block,
                head.textBlockBeginIndex, inner.textBlockBeginIndex, picture.textBlockBeginIndex, tail.textBlockBeginIndex);
            head.replaceText(0, 3, "XY");
            trace("edit", inner.textBlockBeginIndex, picture.textBlockBeginIndex, tail.textBlockBeginIndex);
            group.ungroupElements(1);
            trace("ungroup", tail.textBlock === block, tail.textBlockBeginIndex,
                inner.textBlock === null, inner.textBlockBeginIndex);

            tab.position = 50;
            tabs.length = 0;
            justify.letterSpacing = false;
            var saved:Vector.<TabStop> = block.tabStops;
            var copy:SpaceJustifier = block.textJustifier as SpaceJustifier;
            trace("snapshot", saved.length, saved[1].position, saved[1].decimalAlignmentToken,
                saved[1] !== tab, copy.locale, copy.lineJustification, copy.letterSpacing);
            saved[1].position = 60;
            copy.letterSpacing = false;
            trace("isolated", block.tabStops[1].position, SpaceJustifier(block.textJustifier).letterSpacing);
            var cloned:SpaceJustifier = justify.clone() as SpaceJustifier;
            cloned.lineJustification = "unjustified";
            trace("clone", cloned !== justify, justify.lineJustification, cloned.locale,
                cloned.letterSpacing);
            var ja:TextJustifier = TextJustifier.getJustifierForLocale("ja-JP");
            var en:TextJustifier = TextJustifier.getJustifierForLocale("en_US");
            trace("factory", ja is EastAsianJustifier, EastAsianJustifier(ja).justificationStyle,
                ja.locale, en is SpaceJustifier, en.lineJustification);
            block.textJustifier = ja;
            EastAsianJustifier(ja).justificationStyle = "pushOutOnly";
            trace("east", EastAsianJustifier(block.textJustifier).justificationStyle,
                EastAsianJustifier(ja.clone()).justificationStyle);

            // EN: Reject all invalid mutations without losing the previous state.
            // RU: Отклонить неверные изменения с сохранением прежнего состояния.
            var other:TextBlock = new TextBlock(new TextElement("other"));
            try { other.content = group; }
            catch (e:ArgumentError) { trace("owned", other.content.text, group.textBlock === block); }
            try { other.content = tail; }
            catch (e2:ArgumentError) { trace("child", other.content.text, tail.textBlock === block); }
            saved[0].position = 70;
            try { block.tabStops = saved; }
            catch (e3:ArgumentError) { trace("order", block.tabStops[0].position, block.tabStops[1].position); }
            saved[0] = null;
            try { block.tabStops = saved; }
            catch (e4:ArgumentError) { trace("nulltab", block.tabStops.length); }
            try { tab.position = -1; }
            catch (e5:ArgumentError) { trace("tabrange", tab.position); }
            try { block.lineRotation = "auto"; }
            catch (e6:ArgumentError) { trace("rotation", block.lineRotation); }
            try { block.bidiLevel = -1; }
            catch (e7:ArgumentError) { trace("bidi", block.bidiLevel); }

            var dynamicBlock:Object = block;
            trace("members", "content" in dynamicBlock, dynamicBlock.hasOwnProperty("tabStops"),
                dynamicBlock.propertyIsEnumerable("content"), "createTextLine" in dynamicBlock);
            trace("lines", block.firstLine === null, block.lastLine === null, block.firstInvalidLine === null,
                block.textLineCreationResult === null);
            block.userData = 73;
            block.content = null;
            other.content = group;
            trace("move", block.content === null, block.userData, group.textBlock === other,
                tail.textBlockBeginIndex, other.textJustifier is SpaceJustifier);
            other.content = null;
            trace("detached", tail.textBlock === null, tail.textBlockBeginIndex, group.textBlock === null);
            trace("empty", other.createTextLine() === null, other.textLineCreationResult);
            other.content = new TextElement("unformatted");
            try { other.createTextLine(); }
            catch (e8:Error) { trace("unformatted", other.firstLine === null, other.textLineCreationResult === null); }
            other.content = new TextElement("Missing", new ElementFormat(new FontDescription("FVM Unregistered Face")));
            try { other.createTextLine(); }
            catch (e9:Error) { trace("missing face", other.firstLine === null, other.textLineCreationResult === null); }
        }
    }
}
