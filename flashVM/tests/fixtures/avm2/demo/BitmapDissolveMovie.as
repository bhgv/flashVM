// Copyright (c) 2026 bhgv
// EN: Check both pixel dissolve modes without prescribing the random pixel order.
// RU: Проверить оба режима растворения без привязки к случайному порядку пикселей.
package demo
{
    import flash.display.BitmapData;
    import flash.display.MovieClip;
    import flash.geom.Point;
    import flash.geom.Rectangle;


    public final class BitmapDissolveMovie extends MovieClip
    {
        // EN: Continue a copy with its returned seed, then verify the exact final pixels.
        // RU: Продолжить копирование с возвращённым состоянием и сверить конечные пиксели.
        public function BitmapDissolveMovie()
        {
            var source:BitmapData = new BitmapData(4, 3, true, 0x80446688);
            source.setPixel32(2, 1, 0xff225500);
            var destination:BitmapData = new BitmapData(6, 4, true, 0);
            var box:Rectangle = new Rectangle(1, 1, 3, 2);
            var point:Point = new Point(2, 1);
            var dissolve:Function = destination.pixelDissolve;
            var seed:int = dissolve(source, box, point, 0, 2);
            trace("subset", dissolve.length, countFilled(destination), seed is int);
            dissolve(source, box, point, seed, 4);
            var correct:Boolean = true;
            for (var y:int = 0; y < 4; ++y)
            {
                for (var x:int = 0; x < 6; ++x)
                {
                    var expected:uint = x >= 2 && x < 5 && y >= 1 && y < 3 ?
                        source.getPixel32(x - 1, y) : 0;
                    correct = correct && destination.getPixel32(x, y) === expected;
                }
            }
            trace("all pixels", correct, countFilled(destination));
            inPlace();
            invalidArguments(destination, source, box, point);
        }


        // EN: A zero count selects one thirtieth of the region and ignores the destination.
        // RU: Нулевой счётчик выбирает одну тридцатую области и игнорирует точку назначения.
        private function inPlace():void
        {
            var pixels:BitmapData = new BitmapData(32, 4, true, 0);
            var region:Rectangle = new Rectangle(1, 1, 30, 2);
            pixels.pixelDissolve(pixels, region, new Point(-100, -100), 0, 0, 0x80113355);
            var covered:Rectangle = pixels.getColorBoundsRect(0xffffffff, 0x80113355);
            trace("in place", countFilled(pixels), region.containsRect(covered),
                pixels.getPixel32(0, 0) === 0);
        }


        // EN: Verify catchable errors and preservation of the live destination.
        // RU: Проверить перехватываемые ошибки и сохранение пикселей назначения.
        private function invalidArguments(destination:BitmapData, source:BitmapData, box:Rectangle, point:Point):void
        {
            try
            {
                destination.pixelDissolve(source, box, point, 0, -1);
            }
            catch (negative:TypeError)
            {
                trace("negative", countFilled(destination));
            }
            try
            {
                destination.pixelDissolve(source, box, null);
            }
            catch (missing:TypeError)
            {
                trace("null point", countFilled(destination));
            }
        }


        // EN: Count the alpha-bearing pixels in the complete borrowed bitmap.
        // RU: Посчитать пиксели с ненулевой прозрачностью во всём заимствованном растре.
        private function countFilled(pixels:BitmapData):int
        {
            var count:int = 0;
            for (var y:int = 0; y < pixels.height; ++y)
            {
                for (var x:int = 0; x < pixels.width; ++x)
                {
                    if ((pixels.getPixel32(x, y) >>> 24) != 0)
                    {
                        ++count;
                    }
                }
            }
            return count;
        }
    }
}
