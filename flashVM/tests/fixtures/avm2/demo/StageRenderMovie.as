/* Copyright (c) 2026 bhgv
 * EN: Trace invalidation and render broadcasts around the host presentation boundary.
 * RU: Проследить запросы и события render у границы вывода хоста.
 */
package demo
{
    import flash.display.MovieClip;
    import flash.display.Shape;
    import flash.events.Event;

    public class StageRenderMovie extends MovieClip
    {
        private var tick:int;
        private var detached:Shape = new Shape();
        private var again:Boolean;

        /* EN: Register two targets and request rendering from the exit phase on tick two.
         * RU: Зарегистрировать две цели и запросить вывод в фазе выхода второго тика. */
        public function StageRenderMovie()
        {
            addEventListener("exitFrame", onExit);
            addEventListener(Event.RENDER, onRender);
            detached.addEventListener(Event.RENDER, onDetached);
        }

        /* EN: Repeated invalidation in one tick must schedule one presentation event.
         * RU: Повторные запросы внутри тика должны дать одно событие вывода. */
        private function onExit(event:Event):void
        {
            ++tick;
            trace("exit|" + tick);
            if (tick === 2)
            {
                stage.invalidate();
                var request:Function = stage.invalidate;
                request();
                trace("requested");
            }
            if (tick === 3)
            {
                detached.removeEventListener(Event.RENDER, onDetached);
            }
        }

        /* EN: Verify event flags and allow a handler to request a later presentation.
         * RU: Проверить флаги события и запросить следующий вывод из обработчика. */
        private function onRender(event:Event):void
        {
            trace("render|" + tick + "|" + (event.target === this) + "|" +
                (event.currentTarget === this) + "|" + event.bubbles + "|" + event.cancelable);
            if (tick === 2 && !again)
            {
                again = true;
                stage.invalidate();
            }
        }

        /* EN: Observe delivery to a retained display object outside the live tree.
         * RU: Проверить доставку удерживаемому объекту вне дерева сцены. */
        private function onDetached(event:Event):void
        {
            trace("detached|" + tick + "|" + (event.target === detached) + "|" + (detached.stage === null));
        }
    }
}
