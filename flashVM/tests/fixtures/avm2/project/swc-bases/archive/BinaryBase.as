// Copyright (c) 2026 bhgv
// EN: Link this base to BinaryRoot from a separate SWC.
// RU: Связать эту базу с BinaryRoot из отдельного SWC.
package archive
{
    public class BinaryBase extends BinaryRoot
    {
        // EN: Forward seed after adding the fixture's offset. / RU: Передать seed со смещением.
        public function BinaryBase(seed:Number = 3)
        {
            super(seed + 2);
        }


        // EN: Multiply the inherited balance by factor. / RU: Умножить унаследованное поле на factor.
        public function rate(factor:Number = 2):Number
        {
            return this.balance * factor;
        }


        // EN: Call both interface levels on the source subclass.
        // RU: Вызвать оба уровня интерфейса на подклассе из исходника.
        public final function checkContract():void
        {
            var score:IBinaryScore = this as IBinaryScore;
            var reading:IBinaryReading = score;
            trace(score.rate(3));
            trace(reading.balance);
        }
    }
}
