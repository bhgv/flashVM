// Copyright (c) 2026 bhgv
// [GC:] EN: Retain a cloned format and its font solely through managed fields.
// RU: Удержать копию стиля и шрифт только через управляемые поля.
package
{
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.text.engine.ElementFormat;
    import flash.text.engine.FontDescription;


    public final class ElementFormatGCMovie extends MovieClip
    {
        private var retained:ElementFormat; // [GC:] EN/RU: Sole surviving root / Единственный корень.
        private var frames:int = 0;          // EN/RU: Exit-frame count / Число exit-frame.


        // EN: Release temporary references before the runner's first collection.
        // RU: Освободить временные ссылки до первого сбора тестового runner.
        public function ElementFormatGCMovie()
        {
            super();
            var description:FontDescription = new FontDescription("Шрифт", "bold");
            var style:ElementFormat = new ElementFormat(description, 18);
            style.locale = "ru";
            style.locked = true;
            retained = style.clone();
            addEventListener(Event.EXIT_FRAME, verifyAfterGC);
            trace("created", retained.fontSize, retained.locked);
        }


        // [GC:] EN: The host collects after the first tick. Follow the retained
        // style's managed font and class references on the second tick.
        // RU: Хост запускает GC после первого такта. На втором такте
        // прочитать удерживаемые ссылки стиля на шрифт и класс.
        private function verifyAfterGC(event:Event):void
        {
            frames++;
            if (frames != 2)
            {
                return;
            }
            var face:FontDescription = retained.fontDescription;
            trace("retained", retained.fontSize, retained.locale,
                face.fontName, face.fontWeight, face.locked,
                retained.constructor === ElementFormat, face.constructor === FontDescription);
            retained.fontSize = 21;
            trace("edited", retained.fontSize);
            removeEventListener(Event.EXIT_FRAME, verifyAfterGC);
            retained = null;
        }
    }
}
