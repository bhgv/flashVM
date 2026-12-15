// Copyright (c) 2026 bhgv
// EN: Supply a binary Sprite base with one required constructor parameter.
// RU: Предоставить двоичную базу Sprite с обязательным параметром конструктора.
package archive
{
    import flash.display.Sprite;

    public class BinaryRoot extends Sprite
    {
        private var stored:Number; // Constructor and accessor storage. / Данные аксессоров.
        protected var offset:Number = 2; // Shared subclass state. / Поле подклассов.


        // EN: Initialize Sprite and store the supplied seed. / RU: Инициализировать Sprite и сохранить seed.
        public function BinaryRoot(seed:Number)
        {
            super();
            this.stored = seed;
        }


        // EN: Read the stored value. / RU: Прочитать сохранённое значение.
        public function get balance():Number
        {
            return this.stored;
        }


        // EN: Replace storage with value. / RU: Записать value.
        public function set balance(value:Number):void
        {
            this.stored = value;
        }


        // EN: Return the next value with a final method. / RU: Вернуть следующее число методом final.
        public final function stable():Number
        {
            return this.stored + 1;
        }


        // EN: Calculate a value through the protected field and supplied amount.
        // RU: Вычислить значение с защищённым полем и переданной суммой.
        protected function tune(amount:Number = 5):Number
        {
            return this.offset + amount;
        }


        // EN: Check virtual dispatch from inside the binary ancestor.
        // RU: Проверить виртуальный вызов из двоичной базы.
        public final function runTune():Number
        {
            return this.tune(4);
        }
    }
}
