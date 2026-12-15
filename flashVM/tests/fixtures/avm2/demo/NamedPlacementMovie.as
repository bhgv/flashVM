// Copyright (c) 2026 bhgv
// EN: Observe a named slot through insertion, natural removal and an explicit seek.
// RU: Проверить именованный слот при добавлении, обычном удалении и явном переходе.
package demo
{
    import flash.display.MovieClip;
    import flash.events.Event;

    public class NamedPlacementMovie extends MovieClip
    {
        public var arrival:NamedPlacementChild; // Public slot linked to the authored name.
        public var redirectRemoval:Boolean; // Whether the explicit removal listener should redirect.
        private var remembered:NamedPlacementChild; // First published clip identity.
        private var ticks:int; // Number of enterFrame broadcasts received.


        // EN: Observe all three timeline phases. RU: Наблюдать все три фазы шкалы.
        public function NamedPlacementMovie()
        {
            addEventListener(Event.ENTER_FRAME, entering);
            addEventListener("frameConstructed", constructed);
            addFrameScript(0, reached, 1, reached, 2, reached);
        }


        // EN: Inspect the next playhead, then redirect or remove the replacement clip.
        // RU: Проверить очередную позицию, затем вернуться или удалить новый клип.
        private function entering(event:Event):void
        {
            ++ticks;
            trace("enter", ticks, currentFrame, numChildren, arrival, arrival != null && arrival === remembered);
            if (ticks == 2)
            {
                gotoAndStop(2);
                trace("redirect", currentFrame, numChildren, arrival, arrival != null && arrival === remembered);
            }
            else if (ticks == 3)
            {
                redirectRemoval = seekDuringRemoval();
                gotoAndStop(3);
                trace("clear", currentFrame, numChildren, arrival, arrival != null && arrival === remembered);
            }
        }


        // EN: Allow the reentry fixture to seek again during explicit removal.
        // RU: Разрешить отдельной проверке перейти повторно во время явного удаления.
        protected function seekDuringRemoval():Boolean
        {
            return false;
        }


        // EN: Check placement identity when constructors and lifecycle listeners have finished.
        // RU: Проверить идентичность потомка после конструкторов и событий его жизненного цикла.
        private function constructed(event:Event):void
        {
            trace("constructed", currentFrame, numChildren, arrival, arrival != null && arrival === remembered);
            if (arrival != null && remembered == null)
            {
                remembered = arrival;
            }
        }


        // EN: Record the reached frame at script dispatch. RU: Записать номер кадра при вызове скрипта.
        private function reached():void
        {
            trace("script", currentFrame);
        }
    }
}
