// Copyright (c) 2026 bhgv
// EN: Fill two regions which touch only diagonally and render a transparent replacement.
// RU: Залить две области с касанием по диагонали и отрисовать прозрачную замену.
package demo
{
    import flash.display.Bitmap;
    import flash.display.BitmapData;
    import flash.display.Sprite;
    import flash.geom.Rectangle;

    public class BitmapFloodPixels extends Sprite
    {
        // EN: Build three blue regions separated by a one-pixel wall and fill two of them.
        // RU: Разделить три синие области стенкой в один пиксель и залить две из них.
        public function BitmapFloodPixels()
        {
            var data:BitmapData = new BitmapData(7, 5, true, 0xff204080);
            var wall:uint = 0xff402010;
            data.fillRect(new Rectangle(2, 0, 1, 2), wall);
            data.fillRect(new Rectangle(0, 2, 2, 3), wall);
            data.fillRect(new Rectangle(3, 2, 4, 1), wall);
            data.fillRect(new Rectangle(5, 3, 2, 2), wall);
            data.setPixel32(2, 4, wall);
            data.floodFill(0, 0, 0xff309060);
            data.floodFill(2, 2, 0);

            var image:Bitmap = new Bitmap(data);
            image.x = 8;
            image.y = 6;
            addChild(image);
        }
    }
}
