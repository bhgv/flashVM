// Copyright (c) 2026 bhgv
// EN: Probe the timeline name at construction, addition and removal.
// RU: Проверить имя размещения в конструкторе и при добавлении и удалении.
package demo
{
    import flash.display.MovieClip;
    import flash.events.Event;

    public class NamedPlacementChild extends MovieClip
    {
        // EN: Check whether both access paths already resolve to this clip.
        // RU: Проверить, указывают ли оба пути доступа на этот клип.
        public function NamedPlacementChild()
        {
            var owner:NamedPlacementMovie = root as NamedPlacementMovie;
            trace("constructor", owner.arrival === this, owner.getChildAt(0) === this);
            addEventListener(Event.ADDED, observe);
            addEventListener(Event.ADDED_TO_STAGE, observe);
            addEventListener(Event.REMOVED, observe);
            addEventListener(Event.REMOVED_FROM_STAGE, observe);
        }


        // EN: Inspect the old or new parent and its slot from a lifecycle handler.
        // RU: Прочитать старого или нового родителя и его слот из обработчика события.
        private function observe(event:Event):void
        {
            var owner:NamedPlacementMovie = event.currentTarget.parent as NamedPlacementMovie;
            if (event.type == Event.REMOVED && owner != null && owner.redirectRemoval)
            {
                owner.redirectRemoval = false;
                owner.gotoAndStop(1);
                trace("inner", owner.currentFrame, owner.numChildren, owner.arrival === this);
            }
            trace(event.type, owner != null, owner != null && owner.arrival === this, root != null, stage != null,
                owner ? owner.numChildren : -1, owner ? owner.contains(this) : false,
                owner ? owner.getChildByName("arrival") === this : false);
        }
    }
}
