/* Copyright (c) 2026 bhgv
 * EN: Keep a GraphicsPath member across host GC and append in a later frame.
 * RU: Удержать поле GraphicsPath через GC хоста и добавить команду в следующем кадре.
 */
package
{
    import flash.display.GraphicsPath;
    import flash.display.MovieClip;
    import flash.events.Event;

    public class GraphicsPathObjectGCMovie extends MovieClip
    {
        private var retained:GraphicsPath;
        private var frames:int = 0;

        public function GraphicsPathObjectGCMovie()
        {
            super();
            // EN: Only the GraphicsPath retains its two vectors after return.
            // RU: После возврата только GraphicsPath удерживает два вектора.
            retained = new GraphicsPath();
            retained.moveTo(3, 4);
            addEventListener(Event.EXIT_FRAME, verifyAfterGC);
            trace("created", retained.commands.length, retained.data.length);
        }

        private function verifyAfterGC(event:Event):void
        {
            // EN: Skip the first exit-frame; the host runs GC before advancing.
            // RU: Пропустить первый exit-frame; хост вызывает GC до продвижения.
            frames++;
            if (frames != 2)
            {
                return;
            }
            retained.lineTo(9, 10);
            trace("retained", retained.commands.join(","), retained.data.join(","));
            removeEventListener(Event.EXIT_FRAME, verifyAfterGC);
        }
    }
}
