/* Copyright (c) 2026 bhgv
 * EN: Compare bulk ARGB transfer with one ByteArray read and bitmap write per pixel.
 * RU: Сравнить пакетную передачу ARGB с чтением ByteArray и записью каждого пикселя.
 */
package
{
    import flash.display.BitmapData;
    import flash.display.MovieClip;
    import flash.geom.Rectangle;
    import flash.utils.ByteArray;

    public final class PixelsBench extends MovieClip
    {
        /* EN: Prepare one common source and perform 12 writes of the same rectangle.
         * CONFIG selects one path at compile time. Trace verifies the cursor and pixel.
         * RU: Подготовить общий источник и записать один прямоугольник 12 раз.
         * CONFIG выбирает путь при сборке. Trace сверяет курсор и пиксель. */
        public function PixelsBench()
        {
            var extent:int = 40;
            var target:BitmapData = new BitmapData(extent, extent, true, 0);
            var bytes:ByteArray = new ByteArray();
            var rectangle:Rectangle = target.rect;
            for (var i:int = 0; i < extent * extent; ++i)
            {
                bytes.writeUnsignedInt(0xff224466);
            }
            for (var count:int = 0; count < 12; ++count)
            {
                bytes.position = 0;
                CONFIG::bulk
                {
                    target.setPixels(rectangle, bytes);
                }
                CONFIG::oneByOne
                {
                    for (var y:int = 0; y < extent; ++y)
                    {
                        for (var x:int = 0; x < extent; ++x)
                        {
                            target.setPixel32(x, y, bytes.readUnsignedInt());
                        }
                    }
                }
            }
            trace(bytes.position === bytes.length && target.getPixel32(extent - 1, extent - 1) === uint(0xff224466));
        }
    }
}
