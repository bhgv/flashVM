/* Copyright (c) 2026 bhgv
 * EN: Check real clipped pixels, backing colors and world-space hits through AS3.
 * RU: Сверить отсечение пикселей, цвет фона и попадание в координатах сцены через AS3.
 */
package demo
{
    import flash.display.BitmapData;
    import flash.display.Sprite;
    import flash.geom.Point;
    import flash.geom.Rectangle;

    public final class Player9ViewportMovie extends Sprite
    {
        private var outer:Sprite = new Sprite();
        private var picture:Sprite = new Sprite();
        private var target:BitmapData = new BitmapData(40, 40, true, 0);


        /* EN: Assign independent viewports and trace visible and excluded samples.
         * RU: Назначить независимые области и вывести видимые и отсечённые отсчёты. */
        public function Player9ViewportMovie()
        {
            addChild(outer);
            outer.addChild(picture);
            picture.x = 10;
            picture.y = 3;
            picture.graphics.beginFill(0xff0000);
            picture.graphics.drawRect(0, 0, 6, 10);
            picture.graphics.endFill();
            picture.graphics.beginFill(0x0000ff);
            picture.graphics.drawRect(10, 0, 8, 10);
            picture.graphics.endFill();

            trace("default viewport", picture.scrollRect === null, picture.opaqueBackground === null);
            var requested:Rectangle = new Rectangle(4, 0, 9, 10);
            picture.scrollRect = requested;
            picture.opaqueBackground = 0xff00ff00;
            requested.x = 0;
            var copy:Rectangle = picture.scrollRect;
            copy.width = 3;
            trace("viewport copy", picture.scrollRect.x, picture.scrollRect.width, picture.opaqueBackground);
            raster();
            trace("clipped pixels", rgb(10, 4), rgb(14, 4), rgb(17, 4), rgb(19, 4));
            trace("clipped hits", picture.hitTestPoint(11, 4, true), picture.hitTestPoint(14, 4, true),
                picture.hitTestPoint(20, 4, true));
            var origin:Point = picture.localToGlobal(new Point(4, 0));
            trace("projected origin", origin.x, origin.y);

            outer.scrollRect = new Rectangle(9, 0, 8, 9);
            raster();
            trace("nested pixels", rgb(1, 4), rgb(5, 4), rgb(7, 4), rgb(8, 4), rgb(4, 9));
            trace("nested hits", picture.hitTestPoint(1, 4, true), picture.hitTestPoint(8, 4, true));
            outer.scrollRect = null;
            picture.rotation = 90;
            raster();
            trace("rotated pixels", rgb(8, 3), rgb(8, 7), rgb(8, 10), rgb(8, 12));

            picture.rotation = 0;
            picture.scrollRect = null;
            raster();
            trace("background pixels", rgb(11, 4), rgb(17, 4), rgb(26, 4), rgb(28, 4));
            picture.opaqueBackground = null;
            raster();
            trace("cleared pixels", rgb(11, 4), rgb(17, 4), rgb(26, 4));
        }


        /* EN: Replace output pixels through the ordinary BitmapData.draw path.
         * RU: Заменить выходные пиксели через штатный BitmapData.draw. */
        private function raster():void
        {
            target.fillRect(target.rect, 0);
            target.draw(outer);
        }


        /* EN: Return one straight ARGB value in hexadecimal.
         * RU: Вернуть одно значение ARGB в шестнадцатеричном виде. */
        private function rgb(x:int, y:int):String
        {
            return target.getPixel32(x, y).toString(16);
        }
    }
}
