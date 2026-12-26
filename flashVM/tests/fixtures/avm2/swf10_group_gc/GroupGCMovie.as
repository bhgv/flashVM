// Copyright (c) 2026 bhgv
// [GC:] EN: Retain a parent and siblings solely from one child across collection.
// RU: Удержать родителя и соседей только через одного ребёнка при сборке мусора.
package
{
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.text.engine.ContentElement;
    import flash.text.engine.TextElement;
    import flash.text.engine.GroupElement;
    import flash.text.engine.GraphicElement;


    public final class GroupGCMovie extends MovieClip
    {
        private var retained:TextElement; // [GC:] Only external tree root / Единственный внешний корень дерева.
        private var frame:int = 0;         // Frame index / Номер кадра.


        // EN: Build cyclic ownership links and return without retaining the parent separately.
        // RU: Создать двусторонние связи и не удерживать отдельно родителя.
        public function GroupGCMovie()
        {
            super();
            retained = new TextElement("root");
            var items:Vector.<ContentElement> = new Vector.<ContentElement>();
            items.push(retained, new GraphicElement(), new TextElement("tail"));
            var group:GroupElement = new GroupElement(items);
            addEventListener(Event.EXIT_FRAME, verify);
            trace("created", group.elementCount);
        }


        // [GC:] EN: Inspect after forced GC on previous tick; detach and release tree.
        // RU: Проверить после принудительного GC предыдущего такта, отсоединить и освободить дерево.
        private function verify(event:Event):void
        {
            frame++;
            if (frame != 2)
            {
                return;
            }
            var group:GroupElement = retained.groupElement;
            trace("retained", group.text, group.rawText.length,
                group.getElementAt(0) === retained, group.getElementAt(1) is GraphicElement);
            var removed:Vector.<ContentElement> = group.replaceElements(0, 3, null);
            trace("detached", removed.length, group.elementCount, retained.groupElement === null);
            retained = null;
            removeEventListener(Event.EXIT_FRAME, verify);
        }
    }
}
