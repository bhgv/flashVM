// Copyright (c) 2026 bhgv
// [GC:] EN: Retain FTE leaf references only through a typed vector.
// RU: Удержать ссылки листьев FTE только через типизированный вектор.
package
{
    import flash.display.MovieClip;
    import flash.display.Shape;
    import flash.events.Event;
    import flash.events.EventDispatcher;
    import flash.text.engine.ContentElement;
    import flash.text.engine.ElementFormat;
    import flash.text.engine.FontDescription;
    import flash.text.engine.GraphicElement;
    import flash.text.engine.TextElement;


    public final class ContentElementGCMovie extends MovieClip
    {
        private var retained:Vector.<ContentElement>; // [GC:] Root / Корень.
        private var frames:int = 0;                    // Frame counter / Счётчик кадров.


        // EN: Construct only managed references and release locals on return.
        // RU: Создать управляемые ссылки и освободить локальные при возврате.
        public function ContentElementGCMovie()
        {
            super();
            retained = new Vector.<ContentElement>();
            var format:ElementFormat = new ElementFormat(new FontDescription("Body"), 17);
            var text:TextElement = new TextElement("сохранено", format, new EventDispatcher());
            text.userData = {name:"payload"};
            var shape:Shape = new Shape();
            shape.name = "retainedShape";
            shape.scaleX = 4;
            shape.scaleY = 6;
            retained.push(text);
            retained.push(new GraphicElement(shape, 12, 14, format));
            addEventListener(Event.EXIT_FRAME, verifyAfterGC);
            trace("created", retained.length);
        }


        // [GC:] EN: The runner collects after tick one; inspect all strong
        // edges on tick two and then drop the vector.
        // RU: Runner запускает сборку после первого кадра; во втором
        // проверить все сильные ссылки, затем освободить вектор.
        private function verifyAfterGC(event:Event):void
        {
            frames++;
            if (frames != 2)
            {
                return;
            }
            var leaf:ContentElement = retained[0];
            var graphic:GraphicElement = retained[1] as GraphicElement;
            trace("text", leaf.text, leaf.elementFormat.fontDescription.fontName,
                leaf.elementFormat.locked, leaf.eventMirror is EventDispatcher,
                leaf.userData.name, leaf.constructor === TextElement);
            trace("graphic", graphic.graphic.name, graphic.graphic.scaleX, graphic.graphic.scaleY,
                graphic.elementFormat === leaf.elementFormat, graphic.constructor === GraphicElement);
            var text:TextElement = leaf as TextElement;
            text.replaceText(0, 1, "С");
            trace("edited", leaf.text);
            removeEventListener(Event.EXIT_FRAME, verifyAfterGC);
            retained = null;
        }
    }
}
