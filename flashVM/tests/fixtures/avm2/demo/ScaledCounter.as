// Copyright (c) 2026 bhgv
// EN: Override an ordinary method and only the read side of a property.
// RU: Переопределить обычный метод и только чтение свойства.
package demo
{
    public class ScaledCounter extends Counter
    {
        // EN: Initialize the ordinary base with a shifted input.
        // RU: Инициализировать обычную базу со смещённым аргументом.
        public function ScaledCounter(seed:int)
        {
            super(seed + 2);
        }


        // EN: Keep the base update while returning an adjusted result.
        // RU: Сохранить изменение в базе и вернуть вычисленный результат.
        override public function advance(delta:int):int
        {
            return super.advance(delta + 1) + 100;
        }


        // EN: Read via the base getter. The setter is inherited.
        // RU: Прочитать через геттер базы. Сеттер наследуется.
        override public function get reading():int
        {
            return super.reading + 10;
        }
    }
}
