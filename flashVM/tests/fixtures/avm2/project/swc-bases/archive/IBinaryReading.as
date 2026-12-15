// Copyright (c) 2026 bhgv
// EN: Declare the inherited accessor contract in the first SWC.
// RU: Объявить контракт унаследованного аксессора в первом SWC.
package archive
{
    public interface IBinaryReading
    {
        // EN: Return the current balance. / RU: Вернуть текущий баланс.
        function get balance():Number;
    }
}
