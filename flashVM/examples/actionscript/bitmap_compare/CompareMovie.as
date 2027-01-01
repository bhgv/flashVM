/* Copyright (c) 2027 bhgv
 * EN: Inspect color and opacity changes between two snapshots.
 * RU: Сравнить изменения цвета и прозрачности между двумя снимками.
 */
package
{
    import flash.display.Sprite;
    import flash.display.BitmapData;


    // EN: Exercise both scalar and bitmap results in one movie.
    // RU: Получить числа и растр в одном ролике.
    public final class CompareMovie extends Sprite
    {


        // EN: Leave a full block unchanged between the two edited pixels.
        // RU: Оставить между изменёнными пикселями полный блок без изменений.
        public function CompareMovie()
        {
            var before:BitmapData = new BitmapData(2049, 1, true, 0x80402010);
            var after:BitmapData = before.clone();
            trace(before.compare(after));
            trace(before.compare(new BitmapData(1, 2)));
            trace(before.compare(new BitmapData(2049, 2)));
            after.setPixel32(0, 0, 0xff41220d);
            after.setPixel32(2048, 0, 0x91402010);
            var changed:BitmapData = before.compare(after);
            after.dispose();
            trace(changed.getPixel32(0, 0));
            trace(changed.getPixel32(1024, 0));
            trace(changed.getPixel32(2048, 0));
            trace(before.getPixel32(0, 0));
        }
    }
}
