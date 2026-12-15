// Copyright (c) 2026 bhgv
// EN: Supply the source ABI used to compile a binary subclass.
// RU: Задать ABI исходного класса, по которому собирается двоичный подкласс.
package mixed
{
    import flash.display.Sprite;

    public class AuthorBase extends Sprite
    {
        protected var bias:Number = 2; // EN/RU: Initial offset. / Начальное смещение.

        // EN: Return a source-owned protected field through a public method.
        // RU: Вернуть защищённое поле из исходника через открытый метод.
        public function value():Number
        {
            return this.bias;
        }
    }
}
