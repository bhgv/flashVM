// Copyright (c) 2026 bhgv
// EN: Trace the child playhead, display ancestry and frame scripts around removal.
// RU: Отследить кадр потомка, его место на сцене и скрипты при удалении.
package demo
{
    import flash.display.MovieClip;
    import flash.events.Event;

    public class WrapPlaybackChild extends MovieClip
    {
        private static const EVENTS:Array = [Event.ENTER_FRAME, "frameConstructed",
            Event.ADDED, Event.ADDED_TO_STAGE, Event.REMOVED, Event.REMOVED_FROM_STAGE];


        // EN: Register both frame scripts and lifecycle probes on the authored instance.
        // RU: Подключить оба кадровых скрипта и события на авторском экземпляре.
        public function WrapPlaybackChild()
        {
            trace("child constructed");
            addFrameScript(0, first, 1, second);
            for each (var type:String in EVENTS)
            {
                addEventListener(type, receive);
            }
        }


        // EN: Record the first script with its placement. RU: Записать первый скрипт и его размещение.
        private function first():void
        {
            state("child script 1");
        }


        // EN: Record the second script even after removal. RU: Записать второй скрипт после удаления.
        private function second():void
        {
            state("child script 2");
        }


        // EN: Record the current absolute frame and the target's ancestry.
        // RU: Записать текущий абсолютный кадр и положение объекта на сцене.
        private function state(label:String):void
        {
            trace(label, currentFrame, parent != null, stage != null);
        }


        // EN: Share the same layout trace across broadcast and lifecycle events.
        // RU: Использовать один вид трассы для рассылок и событий размещения.
        private function receive(event:Event):void
        {
            state(event.type);
        }
    }
}
