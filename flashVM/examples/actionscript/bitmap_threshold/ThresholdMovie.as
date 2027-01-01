/* Copyright (c) 2027 bhgv
 * EN: Apply a masked threshold while shifting a row in place.
 * RU: Применить порог с маской при сдвиге строки на месте.
 */
package
{
    import flash.display.Sprite;
    import flash.display.BitmapData;
    import flash.geom.Rectangle;
    import flash.geom.Point;


    public final class ThresholdMovie extends Sprite
    {


        // EN: Replace red with blue and copy other pixels one column to the right.
        // RU: Заменить красный синим, остальные пиксели перенести на столбец вправо.
        public function ThresholdMovie()
        {
            var row:BitmapData = new BitmapData(4, 1, true, 0xff00ff00);
            row.setPixel32(0, 0, 0x80ff0000);
            row.setPixel32(2, 0, 0xffff0000);
            var area:Rectangle = new Rectangle(0, 0, 4, 1);
            var shift:Point = new Point(1, 0);
            var count:uint = row.threshold(row, area, shift, "==", 0xff0000, 0xff0000ff, 0xffffff, true);
            trace(count);
            trace(row.getPixel(1, 0));
            trace(row.getPixel(2, 0));
            trace(row.getPixel(3, 0));
        }
    }
}
