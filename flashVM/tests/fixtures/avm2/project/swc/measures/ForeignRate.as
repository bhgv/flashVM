// Copyright (c) 2026 bhgv
// EN: Use a static slot initialized by a different Flex script.
// RU: Использовать статическое поле, заданное другим скриптом Flex.
package measures
{
    public final class ForeignRate
    {
        private static var multiplier:Number = 3;

        public static function rate(quantity:Number):Number
        {
            return multiplier * quantity;
        }
    }
}
