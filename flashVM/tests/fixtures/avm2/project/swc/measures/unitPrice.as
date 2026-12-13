// Copyright (c) 2026 bhgv
// EN: Exercise imports and the separate lazy class script inside a Flex SWC.
// RU: Проверить импорт и отдельный ленивый скрипт класса в SWC Flex.
package measures
{
    public function unitPrice(quantity:Number, adjustment:Number):Number
    {
        return ForeignRate.rate(quantity) + adjustment;
    }
}
