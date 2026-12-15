// Copyright (c) 2026 bhgv
// EN: Check clipped in-place palette mapping, AS3 conversion and numeric formatting.
// RU: Проверить обрезанное преобразование на месте, приведение AS3 и формат чисел.
package demo
{
    import flash.display.BitmapData;
    import flash.display.Sprite;
    import flash.geom.Point;
    import flash.geom.Rectangle;

    public class PaletteMovie extends Sprite
    {
        public function PaletteMovie()
        {
            var image:BitmapData = new BitmapData(4, 1, false);
            for (var x:int = 0; x < 4; ++x)
            {
                image.setPixel(x, 0, (x + 1) << 16);
            }
            image.paletteMap(image, new Rectangle(0, 0, 4, 1), new Point(1, 0),
                [0, 0x010203, 0x020304, 0x030405]);
            trace("alias", image.getPixel(0, 0).toString(16), image.getPixel(1, 0).toString(16),
                image.getPixel(2, 0).toString(16), image.getPixel(3, 0).toString(16));

            var pixel:BitmapData = new BitmapData(1, 1, true, 0xff010000);
            var region:Rectangle = new Rectangle(0, 0, 1, 1);
            var destination:Point = new Point(0, 0);
            var green:Array = [];
            var red:Array = [null, 0];
            red[0] = {valueOf: function():uint {
                trace("convert red");
                red[1] = 0x100000;
                green[0] = 0x2200;
                return 0;
            }};
            pixel.paletteMap(pixel, region, destination, red, green);
            trace(pixel.getPixel32(0, 0).toString(16));

            var failing:Array = [];
            failing[0] = {valueOf: function():uint {
                throw new Error("palette conversion");
            }};
            try
            {
                pixel.paletteMap(pixel, region, destination, failing);
            }
            catch (caught:Error)
            {
                trace(caught.message);
            }
            trace(pixel.getPixel32(0, 0).toString(16));

            var sample:* = -35.9;
            trace(sample.toString(36), Number.NaN.toString(16), uint.MAX_VALUE.toString(16));
            trace(sample["valueOf"]());
            try
            {
                trace(sample.toString(1));
            }
            catch (range:RangeError)
            {
                trace("radix", range.errorID);
            }
        }
    }
}
