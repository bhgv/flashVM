// Copyright (c) 2026 bhgv
// EN: Provide ordinary Object fields and accessors without a display resource.
// RU: Предоставить поля и аксессоры обычного Object без ресурса сцены.
package demo
{
    public class Counter
    {
        private var value:int;              // Fixed field of the ordinary base instance.


        // EN: Initialize the fixed field. RU: Инициализировать фиксированное поле.
        public function Counter(seed:int)
        {
            value = seed;
        }


        // EN: Advance the field and return it. RU: Увеличить поле и вернуть значение.
        public function advance(delta:int):int
        {
            value = value + delta;
            return value;
        }


        // EN: Read the field. RU: Прочитать поле.
        public function get reading():int
        {
            return value;
        }


        // EN: Reset the field. RU: Перезаписать поле.
        public function set reading(next:int):void
        {
            value = next;
        }
    }
}
