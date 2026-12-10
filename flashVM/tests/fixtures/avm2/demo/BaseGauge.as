// Copyright (c) 2026 bhgv
// EN: Provide a display base with a protected method, private field and accessor pair.
// RU: Предоставить класс сцены с защищённым методом, закрытым полем и парой аксессоров.
package demo
{
    import flash.display.MovieClip;

    public class BaseGauge extends MovieClip
    {
        private var value:int;              // Owned by BaseGauge only.
        protected var bias:int;             // Shared within this inheritance chain.


        // EN: Initialize the base fields from the caller's argument.
        // RU: Инициализировать поля базы аргументом вызывающей стороны.
        public function BaseGauge(seed:int = 3)
        {
            value = seed;
            bias = seed + 2;
            trace("base", value, bias);
        }


        // EN: Call the virtual evaluator on this instance.
        // RU: Вызвать виртуальное вычисление на текущем экземпляре.
        public function sample(delta:int):int
        {
            return evaluate(delta);
        }


        // EN: Add the private field and inherited input.
        // RU: Сложить закрытое поле и аргумент.
        protected function evaluate(delta:int):int
        {
            return value + bias + delta;
        }


        // EN: Read the private field through its own class.
        // RU: Прочитать закрытое поле через класс-владелец.
        public final function baseValue():int
        {
            return value;
        }


        // EN: Read the field exposed by the accessor.
        // RU: Прочитать поле через аксессор.
        public function get level():int
        {
            return bias;
        }


        // EN: Store the input in the protected field.
        // RU: Записать аргумент в защищённое поле.
        public function set level(next:int):void
        {
            bias = next;
        }
    }
}
