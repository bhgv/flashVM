// Copyright (c) 2026 bhgv
// EN: Paint two independently edited copies of the same transparent bitmap.
// RU: Показать две независимо изменённые копии одного прозрачного растра.
package demo
{
    import flash.display.Bitmap;
    import flash.display.BitmapData;
    import flash.display.Sprite;
    import flash.geom.Rectangle;

    public class BitmapClonePixels extends Sprite
    {
        // EN: Clone a bitmap with a transparent cutout and then change both backings.
        // RU: Скопировать растр с прозрачным вырезом и затем изменить оба хранилища.
        public function BitmapClonePixels()
        {
            var original:BitmapData = new BitmapData(6, 4, true, 0xff204080);
            original.fillRect(new Rectangle(2, 1, 3, 2), 0);
            var cloned:BitmapData = original.clone();
            original.fillRect(new Rectangle(3, 0, 3, 2), 0xffe02010);
            cloned.fillRect(new Rectangle(0, 2, 2, 2), 0xff10a040);

            var first:Bitmap = new Bitmap(original);
            var second:Bitmap = new Bitmap(cloned);
            first.x = 2;
            first.y = 3;
            second.x = 12;
            second.y = 3;
            addChild(first);
            addChild(second);
        }
    }
}
