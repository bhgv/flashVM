// Copyright (c) 2026 bhgv
// [GC:] EN: Keep only a leaf across collection; block and settings must survive.
// RU: Оставить только лист при GC; блок и настройки должны сохраниться.
package
{
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.text.engine.ContentElement;
    import flash.text.engine.TextElement;
    import flash.text.engine.GroupElement;
    import flash.text.engine.TextBlock;
    import flash.text.engine.TabStop;
    import flash.text.engine.SpaceJustifier;

    public final class BlockGCMovie extends MovieClip
    {
        private var retained:TextElement;
        private var frame:int = 0;

        // EN: Establish a cyclic ownership graph with a single external root.
        // RU: Установить циклический граф владения с одним внешним корнем.
        public function BlockGCMovie()
        {
            super();
            retained = new TextElement("tail");
            var pieces:Vector.<ContentElement> = new Vector.<ContentElement>();
            pieces.push(new TextElement("head"), retained);
            var group:GroupElement = new GroupElement(pieces);
            var tabs:Vector.<TabStop> = new Vector.<TabStop>();
            tabs.push(new TabStop("center", 27));
            var block:TextBlock = new TextBlock(group, tabs, new SpaceJustifier("ru"));
            block.userData = 17;
            addEventListener(Event.EXIT_FRAME, verify);
            trace("created", retained.textBlockBeginIndex);
        }

        // EN: On the second tick verify each managed edge, then detach.
        // RU: На втором такте проверить каждую управляемую ссылку, затем отсоединить.
        private function verify(event:Event):void
        {
            if (++frame != 2)
            {
                return;
            }
            var block:TextBlock = retained.textBlock;
            trace("kept", block.content.text, block.tabStops[0].position,
                block.textJustifier.locale, block.userData, retained.textBlockBeginIndex);
            block.content = null;
            trace("removed", retained.textBlock === null, retained.textBlockBeginIndex);
            retained = null;
            removeEventListener(Event.EXIT_FRAME, verify);
        }
    }
}
