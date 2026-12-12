/* Copyright (c) 2026 bhgv
 * EN: Observe a child placed, modified and removed by authored timeline tags.
 * RU: Наблюдать потомка, размещённого, изменённого и удалённого тегами шкалы.
 */
package demo
{
    import flash.display.MovieClip;
    import flash.events.Event;

    public class AuthoredEventsMovie extends MovieClip
    {
        private var placed:MovieClip;

        public function AuthoredEventsMovie()
        {
            placed = getChildAt(0) as MovieClip;
            placed.addEventListener(Event.ADDED_TO_STAGE, stageChange);
            placed.addEventListener(Event.REMOVED_FROM_STAGE, stageChange);
            addEventListener(Event.ADDED, childChange);
            addEventListener(Event.REMOVED, childChange);
        }

        private function childChange(e:Event):void
        {
            trace(e.type + "|" + (e.target === placed) + "|" + e.eventPhase + "|" + numChildren);
        }

        private function stageChange(e:Event):void
        {
            trace(e.type + "|" + (e.target === placed) + "|" + e.eventPhase);
        }
    }
}
