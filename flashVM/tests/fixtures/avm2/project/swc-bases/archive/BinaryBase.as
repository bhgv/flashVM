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
    }
}
