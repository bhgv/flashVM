// Copyright (c) 2026 bhgv
// EN: Extend the accessor contract from the other archive.
// RU: Расширить контракт аксессора из другого архива.
package archive
{
    public interface IBinaryScore extends IBinaryReading
    {
        // EN: Calculate the score with an optional factor. / RU: Вычислить результат с необязательным множителем.
        function rate(factor:Number = 2):Number;
    }
}
