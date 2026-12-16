// Copyright (c) 2026 bhgv
// EN: Compare both directions of an in-place bitmap scroll with an independent frame.
// RU: Сравнить два направления прокрутки растра на месте с независимым кадром.
package demo
{
    import flash.display.Bitmap;
    import flash.display.BitmapData;
    import flash.display.Sprite;
    import flash.geom.Rectangle;

    public class BitmapScrollPixels extends Sprite
    {
        // EN: Scroll copies of the same pattern and leave both exposed edges visible.
        // RU: Прокрутить копии одного рисунка и показать обе открывшиеся кромки.
        public function BitmapScrollPixels()
        {
            var forward:BitmapData = new BitmapData(5, 4, true, 0xffc04020);
            forward.fillRect(new Rectangle(1, 1, 3, 2), 0xff208060);
            forward.setPixel32(2, 1, 0);
            forward.setPixel32(4, 3, 0xff2020c0);
            var backward:BitmapData = forward.clone();
            forward.scroll(1, 1);
            forward.scroll(5, 0);
            backward.scroll(-1, -1);
            backward.scroll(0, -4);

            var right:Bitmap = new Bitmap(forward);
            right.x = 3;
            right.y = 5;
            addChild(right);
            var left:Bitmap = new Bitmap(backward);
            left.x = 13;
            left.y = 5;
            addChild(left);
        }
    }
}
