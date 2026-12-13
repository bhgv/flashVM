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
        private var placed:MovieClip; /* Authored child retained after removal. */

        /* EN: Observe the child and root before the authored frame transitions.
         * RU: Подписаться на события потомка и корня до переходов авторских кадров. */
        public function AuthoredEventsMovie()
        {
            placed = getChildAt(0) as MovieClip;
            placed.addEventListener(Event.ADDED_TO_STAGE, stageChange);
            placed.addEventListener(Event.REMOVED_FROM_STAGE, stageChange);
            addEventListener(Event.ADDED, childChange);
            addEventListener(Event.REMOVED, childChange);
            addEventListener(Event.ENTER_FRAME, tick);
        }


        /* EN: Report the affected display child and the phase of a bubbling event.
         * RU: Записать затронутого потомка и фазу всплывающего события. */
        private function childChange(e:Event):void
        {
            trace(e.type + "|" + (e.target === placed) + "|" + e.eventPhase + "|" + numChildren);
        }


        /* EN: Verify that the stage event reaches the authored child itself.
         * RU: Проверить доставку события Stage самому авторскому потомку. */
        private function stageChange(e:Event):void
        {
            trace(e.type + "|" + (e.target === placed) + "|" + e.eventPhase);
        }


        /* EN: Read the display list when the root receives the frame event.
         * RU: Прочитать список отображения при кадровом событии корня. */
        private function tick(e:Event):void
        {
            trace(e.type + "|" + numChildren);
        }
    }
}
