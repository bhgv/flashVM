// Copyright (c) 2026 bhgv
// EN: Keep an Array subclass's native elements and authored fields across a collection.
// RU: Сохранить нативные элементы и авторские поля подкласса Array после сборки мусора.
package demo
{
    import flash.display.Sprite;
    import flash.events.Event;
    import flash.utils.getQualifiedClassName;
    import flash.utils.getQualifiedSuperclassName;

    public final class ArrayInheritanceMovie extends Sprite
    {
        private var values:ArrayDerivedList;


        // EN: Seed distinct sparse, named and declared values before the host's collection.
        // RU: Записать разреженные элементы, динамическое и объявленное поля до сборки мусора.
        public function ArrayInheritanceMovie()
        {
            values = new ArrayDerivedList("first", "second");
            values[4] = "last";
            values["label"] = "named";
            addEventListener(Event.ENTER_FRAME, check);
            trace("constructed", values.length, values[0], values[1]);
        }


        // EN: Observe aliases and the typed payload on the following tick.
        // RU: Проверить идентичность и типизированное поле на следующем тике.
        private function check(event:Event):void
        {
            removeEventListener(Event.ENTER_FRAME, check);
            var view:Array = values;
            trace("identity", view is ArrayDerivedList, getQualifiedClassName(values), getQualifiedSuperclassName(values));
            trace("retained", values.message(), view[4], values["label"], 3 in view);
            trace("push", view.push("tail"), view[5], delete view[4], 4 in view);
            view.length = 2;
            trace("trimmed", view.length, view[0], view[4]);
        }
    }
}
