// Copyright (c) 2026 bhgv
// EN: Override protected dispatch and delegate accessor operations to the base class.
// RU: Переопределить защищённый вызов и делегировать аксессоры базовому классу.
package demo
{
    public class TunedGauge extends BaseGauge
    {
        private var value:int = 20;         // Distinct from the base's private field.


        // EN: Supply a computed argument to the base constructor.
        // RU: Передать вычисленный аргумент конструктору базы.
        public function TunedGauge(seed:int = 4)
        {
            super(seed + 1);
            trace("derived", value);
        }


        // EN: Call the lexical base implementation and add the private field.
        // RU: Вызвать лексическую реализацию базы и прибавить закрытое поле.
        override protected function evaluate(delta:int):int
        {
            return super.evaluate(delta) + value;
        }


        // EN: Read a field inherited through the protected namespace.
        // RU: Прочитать поле из унаследованного защищённого пространства.
        public function currentBias():int
        {
            return bias;
        }


        // EN: Evaluate the base getter on the same instance and adjust the result.
        // RU: Вызвать геттер базы на том же экземпляре и скорректировать результат.
        override public function get level():int
        {
            return super.level + value;
        }


        // EN: Delegate a converted value to the base setter.
        // RU: Передать преобразованное значение сеттеру базы.
        override public function set level(next:int):void
        {
            super.level = next + 1;
        }
    }
}
