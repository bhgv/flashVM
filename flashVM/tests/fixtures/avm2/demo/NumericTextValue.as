// Copyright (c) 2026 bhgv
// EN: Observe object coercion inside builtin calls.
// RU: Наблюдать преобразование объекта во встроенных вызовах.
package demo
{
    public class NumericTextValue
    {
        public var calls:int;

        // EN: Begin with an empty count. / RU: Начать с нулевого счётчика.
        public function NumericTextValue()
        {
            calls = 0;
        }

        // EN: Record AVM2 numeric conversion order. / RU: Записать порядок числового преобразования.
        public function valueOf():Number
        {
            return ++calls;
        }

        // EN: Keep string coercion visibly distinct. / RU: Сделать строковое преобразование наблюдаемым.
        public function toString():String
        {
            calls += 10;
            return "text";
        }
    }
}
