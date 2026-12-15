// Copyright (c) 2026 bhgv
// EN: Seek to a frame with an authored child after the normal construction pass.
// RU: Перейти к кадру с авторским потомком после обычного построения сцены.
package demo
{
    import flash.display.MovieClip;
    import flash.events.Event;

    public final class LateSeekMovie extends MovieClip
    {
        // EN: Stop the first frame and observe the late construction and exit phases.
        // RU: Остановить первый кадр и наблюдать позднее построение и завершение кадра.
        public function LateSeekMovie()
        {
            stop();
            if (totalFrames == 3)
            {
                addEventListener(Event.ADDED, childAdded);
                addFrameScript(2, frameThree);
            }
            addEventListener("frameConstructed", constructed);
            addEventListener("exitFrame", exited);
            addFrameScript(1, frameTwo);
        }


        // EN: Redirect the parent during the late child's ADDED event.
        // RU: Выполнить новый переход родителя в событии ADDED позднего потомка.
        private function childAdded(event:Event):void
        {
            if (event.target is LateSeekChild)
            {
                removeEventListener(Event.ADDED, childAdded);
                trace("added seek");
                gotoAndStop(3);
            }
        }


        // EN: Verify that the second seek completes before the same exit phase.
        // RU: Проверить второй переход до окончания того же тика.
        private function frameThree():void
        {
            trace("parent frame", currentFrame, getChildByName("lateChild") is LateSeekChild);
        }


        // EN: Enter frame two, then repeat its address inside the next broadcast.
        // RU: Войти во второй кадр, затем повторить его адрес в следующей рассылке.
        private function constructed(event:Event):void
        {
            if (currentFrame == 3)
            {
                return;
            }
            if (currentFrame == 1)
            {
                trace("seek");
            }
            gotoAndStop(2);
        }


        // EN: Verify that the authored child is constructed before its parent's script.
        // RU: Проверить, что авторский потомок создан до скрипта родительского кадра.
        private function frameTwo():void
        {
            trace("parent frame", currentFrame, getChildByName("lateChild") is LateSeekChild);
        }


        // EN: Print the end of each owner's tick to delimit the child's first script.
        // RU: Отметить конец каждого тика владельца, чтобы отличить первый скрипт потомка.
        private function exited(event:Event):void
        {
            trace("exit", currentFrame);
        }
    }
}
