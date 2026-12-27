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
            group = new Sprite();
            if (!("removeChildren" in group))
            {
                trace("hidden");
                return;
            }
            trace("visible");
            addChild(group);
            make(group, "left");
            make(group, "inner1");
            make(group, "inner2");
            make(group, "right");
            group.removeChildren(1, 2);
            trace("inclusive " + names(group));
            try
            {
                group.removeChildren(0, 2);
            }
            catch (e:RangeError)
            {
                trace("range " + e.errorID + " " + names(group));
            }
            group.removeChildren(50);
            group.removeChildren(-1);
            trace("tail outside " + names(group));
            var bound:Function = group["removeChildren"];
            bound(1);
            trace("bound " + names(group));
            group.removeChildren();
            group.removeChildren();
            trace("empty " + group.numChildren);
            try
            {
                group.removeChildren(0, 0);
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
            other = new Sprite();
            addChild(other);
            var first:Sprite = make(group, "first");
            var second:Sprite = make(group, "second");
            moving = make(group, "moved");
            var last:Sprite = make(group, "last");
            first.addEventListener(Event.REMOVED, observe);
            second.addEventListener(Event.REMOVED, observe);
            moving.addEventListener(Event.REMOVED, observe);
            last.addEventListener(Event.REMOVED, observe);
            first.addEventListener(Event.REMOVED, mutate);
            group.removeChildren();
            trace("events " + events);
            trace("survives " + names(group) + " moved detached " + (moving.parent == null));
            trace("destination " + other.numChildren);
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
            for (var i:int = 0; i < owner.numChildren; i++)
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
            if (events != "")
            {
                events += ",";
            }
            events += DisplayObject(event.target).name;
        }


        // EN: On first removal insert an unselected child and transfer a later
        // selected child; both operations use the existing native scene API.
        // RU: При первом удалении добавить невыбранного ребёнка и перенести
        // выбранного позднее; обе операции используют существующий API сцены.
        private function mutate(event:Event):void
        {
            var child:Sprite = new Sprite();
            child.name = "survivor";
            group.addChildAt(child, 0);
            other.addChild(moving);
        }
    }
}
