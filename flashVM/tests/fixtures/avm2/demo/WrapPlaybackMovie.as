// Copyright (c) 2026 bhgv
// EN: Observe a MovieClip removed by a natural wrap before stepping the root again.
// RU: Наблюдать MovieClip, исчезающий при обычном возврате корневой шкалы на первый кадр.
package demo
{
    import flash.display.MovieClip;
    import flash.events.Event;

    public class WrapPlaybackMovie extends MovieClip
    {
        private static const linked:Class = WrapPlaybackChild;
        private var ticks:int;
        private var placed:WrapPlaybackChild; // Keep the first authored instance alive across the wrap.


        // EN: Record script and broadcast order for the two authored root frames.
        // RU: Записать порядок скриптов и рассылок двух авторских кадров корня.
        public function WrapPlaybackMovie()
        {
            addFrameScript(0, first, 1, second);
            addEventListener(Event.ENTER_FRAME, enter);
            addEventListener("frameConstructed", constructed);
        }


        // EN: Show when the first root frame script runs. RU: Показать запуск скрипта первого кадра корня.
        private function first():void
        {
            trace("root script 1");
        }


        // EN: Show when the second root frame script runs. RU: Показать запуск скрипта второго кадра корня.
        private function second():void
        {
            trace("root script 2");
        }


        // EN: Observe the selected root frame, then stop after the third natural tick.
        // RU: Проверить выбранный кадр корня, затем остановиться после третьего обычного тика.
        private function enter(event:Event):void
        {
            ++ticks;
            trace("tick", ticks, currentFrame);
            if (ticks == 3)
            {
                stop();
            }
        }


        // EN: Read the built frame and visible child count during the broadcast.
        // RU: Прочитать построенный кадр и число потомков во время рассылки.
        private function constructed(event:Event):void
        {
            trace("root constructed", currentFrame, numChildren);
            if (placed == null && numChildren > 0)
            {
                placed = getChildAt(0) as WrapPlaybackChild;
            }
        }
    }
}
