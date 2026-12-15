// Copyright (c) 2026 bhgv
// EN: Compare replacement and retention of an authored slot from enterFrame.
// RU: Сравнить замену и сохранение авторской позиции из enterFrame.
package demo
{
    import flash.display.MovieClip;
    import flash.events.Event;

    public class SeekPlacementMovie extends MovieClip
    {
        public var arrival:WrapPlaybackChild; // Bound to the placement at frame two.
        private var ticks:int; // Enter-frame broadcasts since the first script.


        // EN: Observe constructor and script phases on all three root frames.
        // RU: Наблюдать фазы конструкторов и скриптов на трёх кадрах корня.
        public function SeekPlacementMovie()
        {
            addEventListener(Event.ENTER_FRAME, enter);
            addEventListener("frameConstructed", constructed);
            addFrameScript(0, reached, 1, reached, 2, reached);
        }


        // EN: Replace the pending frame, restart the root, then keep the selected placement.
        // RU: Заменить ожидающий кадр, перезапустить корень и сохранить выбранное размещение.
        private function enter(event:Event):void
        {
            ++ticks;
            trace("enter", ticks, currentFrame, numChildren, arrival);
            if (ticks == 1)
            {
                gotoAndStop(3);
            }
            if (ticks == 2)
            {
                gotoAndPlay(1);
            }
            if (ticks == 3)
            {
                gotoAndStop(2);
            }
            if (ticks < 4)
            {
                trace("seek", ticks, currentFrame, numChildren, arrival);
            }
        }


        // EN: Report the published placement after constructors return.
        // RU: Сообщить о готовом размещении после вызова конструкторов.
        private function constructed(event:Event):void
        {
            trace("constructed", currentFrame, numChildren, arrival);
        }


        // EN: Report the root frame whose script was actually executed.
        // RU: Сообщить, скрипт какого кадра корня выполнился.
        private function reached():void
        {
            trace("script", currentFrame);
        }
    }
}
