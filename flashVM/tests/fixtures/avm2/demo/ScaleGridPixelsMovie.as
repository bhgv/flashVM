/* Copyright (c) 2026 bhgv
 * EN: Check nine-slice artwork through the raster path of BitmapData.draw.
 * RU: Проверить отрисовку сетки из девяти участков через BitmapData.draw.
 */
package demo
{
    import flash.display.BitmapData;
    import flash.display.MovieClip;
    import flash.display.Shape;
    import flash.display.Sprite;
    import flash.geom.Rectangle;

    public class ScaleGridPixelsMovie extends MovieClip
    {


        /* EN: Draw the same scaled shape with and without its grid and read interior pixels.
         * RU: Нарисовать одну масштабированную фигуру с сеткой и без неё и прочитать внутренние пиксели. */
        public function ScaleGridPixelsMovie()
        {
            var picture:Sprite = new Sprite();
            var shape:Shape = new Shape();
            shape.graphics.beginFill(0xff0000);
            shape.graphics.drawRect(0, 0, 10, 10);
            shape.graphics.drawRect(90, 90, 10, 10);
            shape.graphics.endFill();
            picture.addChild(shape);
            shape.scaleX = 2;
            shape.scaleY = 2;
            shape.scale9Grid = new Rectangle(10, 10, 80, 80);

            var target:BitmapData = new BitmapData(200, 200, true, 0);
            target.draw(picture);
            trace("pixels|" + (target.getPixel32(5, 5) === uint(0xffff0000)) + "|" +
                (target.getPixel32(15, 5) === uint(0)) + "|" +
                (target.getPixel32(195, 195) === uint(0xffff0000)));

            target.fillRect(target.rect, 0);
            shape.scale9Grid = null;
            target.draw(picture);
            trace("cleared|" + (target.getPixel32(15, 5) === uint(0xffff0000)));
        }
    }
}
