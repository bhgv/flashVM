// Copyright (c) 2026 bhgv
// EN: Compare a clipped channel copy with an independently calculated full frame.
// RU: Сравнить копирование канала с обрезкой и независимо рассчитанный полный кадр.
package demo
{
    import flash.display.Bitmap;
    import flash.display.BitmapData;
    import flash.display.BitmapDataChannel;
    import flash.display.Sprite;
    import flash.geom.Point;
    import flash.geom.Rectangle;

    public class BitmapChannelPixels extends Sprite
    {
        // EN: Copy red into green across the destination's left edge.
        // RU: Скопировать красный канал в зелёный через левый край назначения.
        public function BitmapChannelPixels()
        {
            var source:BitmapData = new BitmapData(4, 4, false, 0xff302010);
            source.fillRect(new Rectangle(2, 2, 1, 2), 0xffb06040);
            var target:BitmapData = new BitmapData(6, 4, false, 0xff402080);
            target.copyChannel(source, new Rectangle(1, 1, 3, 3), new Point(-1, 1),
                BitmapDataChannel.RED, BitmapDataChannel.GREEN);
            var image:Bitmap = new Bitmap(target);
            image.x = 7;
            image.y = 4;
            addChild(image);
        }
    }
}
