// Copyright (c) 2026 bhgv
// EN: Provide a typed sort key with an observable getter.
// RU: Предоставить типизированный ключ с наблюдаемым геттером.
package demo
{
    public class ArraySortRecord
    {
        private var value:int; // Stored sort key. / Хранимый ключ сортировки.
        public var reads:int = 0; // Number of getter calls. / Число вызовов геттера.

        // EN: Retain the supplied key. / RU: Сохранить переданный ключ.
        public function ArraySortRecord(key:int)
        {
            value = key;
        }

        // EN: Count this access and return the key. / RU: Учесть чтение и вернуть ключ.
        public function get rank():int
        {
            ++reads;
            return value;
        }
    }
}
