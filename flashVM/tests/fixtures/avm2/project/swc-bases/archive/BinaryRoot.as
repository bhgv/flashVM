// Copyright (c) 2026 bhgv
// EN: Supply a binary Sprite base with one required constructor parameter.
// RU: Предоставить двоичную базу Sprite с обязательным параметром конструктора.
package archive
{
    import flash.display.Sprite;

    public class BinaryRoot extends Sprite
    {
        private var stored:Number; // Constructor and accessor storage. / Данные аксессоров.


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
    }
}
