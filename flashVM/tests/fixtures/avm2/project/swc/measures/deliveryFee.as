// Copyright (c) 2026 bhgv
// EN: Exercise both a default Number parameter and the rest array.
// RU: Проверить значение Number по умолчанию и массив остальных аргументов.
package measures
{
    public function deliveryFee(base:Number = 2, ... adjustments):Number
    {
        for each (var delta:Number in adjustments)
        {
            base += delta;
        }
        return base;
    }
}
