// Copyright (c) 2026 bhgv
// EN: Test the ordinary .as fallback for a transitive package function.
// RU: Проверить резервное расширение .as для транзитивной функции пакета.
package related
{
    // EN: Multiply the caller's scalar by three.
    // RU: Умножить переданное число на три.
    public function measure(value:Number):Number
    {
        return value * 3;
    }
}
