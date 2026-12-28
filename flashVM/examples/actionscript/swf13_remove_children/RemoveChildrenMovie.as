/* Copyright (c) 2026 bhgv
 * EN: Inclusive display-list ranges, profile admission and reentrant removal.
 * RU: Включительные диапазоны списка, допуск профиля и вложенные удаления.
 */
package
{
    import flash.display.DisplayObject;
    import flash.display.Loader;
    import flash.display.Sprite;
    import flash.events.Event;

    public class RemoveChildrenMovie extends Sprite
    {
        private var group:Sprite;   // Source list / Исходный список.
        private var other:Sprite;   // Transfer destination / Другой родитель.
        private var moving:Sprite;  // Selected object to move / Переносимый объект.
        private var events:String = ""; // Event order / Порядок событий.


        // EN: Exercise profile visibility, defaults, errors, binding and callbacks.
        // RU: Проверить видимость профиля, умолчания, ошибки, связь метода и события.
        public function RemoveChildrenMovie()
        {
            var selected:Sprite = new Sprite();
            this.group = selected;
            if (!("removeChildren" in selected))
            {
                trace("hidden");
                return;
            }
            trace("visible");
            this.addChild(selected);
            this.make(selected, "left");
            this.make(selected, "inner1");
            this.make(selected, "inner2");
            this.make(selected, "right");
            selected.removeChildren(1, 2);
            trace("inclusive " + this.names(selected));
            try
            {
                selected.removeChildren(0, 2);
            }
            catch (e:RangeError)
            {
                trace("range " + e.errorID + " " + this.names(selected));
            }
            selected.removeChildren(50);
            selected.removeChildren(-1);
            trace("tail outside " + this.names(selected));
            var bound:Function = selected["removeChildren"];
            bound(1);
            trace("bound " + this.names(selected));
            selected.removeChildren();
            selected.removeChildren();
            trace("empty " + selected.numChildren);
            try
            {
                selected.removeChildren(0, 0);
            }
            catch (empty:RangeError)
            {
                trace("empty range " + empty.errorID);
            }
            var loader:Loader = new Loader();
            try
            {
                loader.removeChildren();
            }
            catch (owned:Error)
            {
                trace("loader " + owned.errorID);
            }
            var destination:Sprite = new Sprite();
            this.other = destination;
            this.addChild(destination);
            var first:Sprite = this.make(selected, "first");
            var second:Sprite = this.make(selected, "second");
            var moved:Sprite = this.make(selected, "moved");
            this.moving = moved;
            var last:Sprite = this.make(selected, "last");
            first.addEventListener(Event.REMOVED, this.observe);
            second.addEventListener(Event.REMOVED, this.observe);
            moved.addEventListener(Event.REMOVED, this.observe);
            last.addEventListener(Event.REMOVED, this.observe);
            first.addEventListener(Event.REMOVED, this.mutate);
            selected.removeChildren();
            trace("events " + this.events);
            trace("survives " + this.names(selected) + " moved detached " + (moved.parent == null));
            trace("destination " + destination.numChildren);
        }


        // EN: Create and attach a named child to owner, returning the same object.
        // RU: Создать именованного ребёнка у owner и вернуть тот же объект.
        private function make(owner:Sprite, label:String):Sprite
        {
            var child:Sprite = new Sprite();
            child.name = label;
            owner.addChild(child);
            return child;
        }


        // EN: Return current painter-order names from owner, without mutation.
        // RU: Вернуть имена owner в текущем порядке рисования без изменений.
        private function names(owner:Sprite):String
        {
            var result:String = "";
            var i:int = 0;
            for (i = 0; i < owner.numChildren; i++)
            {
                if (i != 0)
                {
                    result += ",";
                }
                result += owner.getChildAt(i).name;
            }
            return result;
        }


        // EN: Append the direct removal target from event in dispatch order.
        // RU: Добавить прямую цель event в последовательность событий удаления.
        private function observe(event:Event):void
        {
            var log:String = this.events;
            if (log != "")
            {
                log += ",";
            }
            var child:DisplayObject = event.target as DisplayObject;
            this.events = log + child.name;
        }


        // EN: On first removal insert an unselected child and transfer a later
        // selected child; both operations use the existing native scene API.
        // RU: При первом удалении добавить невыбранного ребёнка и перенести
        // выбранного позднее; обе операции используют существующий API сцены.
        private function mutate(event:Event):void
        {
            var child:Sprite = new Sprite();
            child.name = "survivor";
            var source:Sprite = this.group;
            var destination:Sprite = this.other;
            source.addChildAt(child, 0);
            destination.addChild(this.moving);
        }
    }
}
