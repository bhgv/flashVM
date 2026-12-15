// Copyright (c) 2026 bhgv
// EN: Observe the selected frame before construction and the effect of frame controls.
// RU: Проверить выбранный кадр до построения и действие команд управления.
package demo
{
    import flash.display.MovieClip;
    import flash.events.Event;

    public class PlayheadMovie extends MovieClip
    {
        private var ticks:int;

        public function PlayheadMovie()
        {
            addFrameScript(0, first, 1, second, 2, third);
            addEventListener(Event.ENTER_FRAME, tick);
            addEventListener("exitFrame", exit);
        }


        private function first():void { trace("script", 1, currentFrame); }
        private function second():void { trace("script", 2, currentFrame); }
        private function third():void { trace("script", 3, currentFrame); }


        private function tick(event:Event):void
        {
            ++ticks;
            trace("tick", ticks, currentFrame, currentLabel);
            if (ticks == 1) {
                stop();
                trace("stop", currentFrame);
            } else if (ticks == 2) {
                play();
                trace("play", currentFrame);
            } else if (ticks == 4) {
                gotoAndStop(2);
                trace("seek", currentFrame);
            } else if (ticks == 5) {
                removeEventListener(Event.ENTER_FRAME, tick);
            }
        }


        private function exit(event:Event):void
        {
            trace("exit", ticks, currentFrame, currentLabel);
            if (ticks == 5) {
                removeEventListener("exitFrame", exit);
            }
        }
    }
}
