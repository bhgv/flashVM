/* Copyright (c) 2026 bhgv
 * EN: Use a projected script mask to clip a spatial BitmapData.draw.
 * RU: Отсечь пространственный BitmapData.draw проецируемой маской скрипта.
 */
package
{
    import flash.display.Bitmap;
    import flash.display.BitmapData;
    import flash.display.MovieClip;
    import flash.geom.PerspectiveProjection;
    import flash.geom.Point;

    public class SpatialBitmapMaskTutorial extends MovieClip
    {

        // EN: Create two separate spatial clips, mask the first, draw and display a bitmap.
        // RU: Создать два пространственных клипа, маскировать первый, нарисовать bitmap и показать.
        public function SpatialBitmapMaskTutorial()
        {
            super();
            var source:MovieClip = new MovieClip();
            source.transform.perspectiveProjection = new PerspectiveProjection();
            var camera:PerspectiveProjection = source.transform.perspectiveProjection;
            camera.focalLength = 100;
            camera.projectionCenter = new Point(0, 0);

            // EN: Target at z=100 covers (10,10)..(40,40) after projection.
            // RU: Цель с z=100 после проекции покрывает (10,10)..(40,40).
            var tile:MovieClip = new MovieClip();
            source.addChild(tile);
            tile.x = 20;
            tile.y = 20;
            tile.z = 100;
            tile.graphics.beginFill(0x33aa66);
            tile.graphics.drawRect(0, 0, 60, 60);
            tile.graphics.endFill();

            // EN: Mask intersects target in (25,20)..(40,30) and is not painted itself.
            // RU: Маска пересекает цель в (25,20)..(40,30), сама не рисуется.
            var stencil:MovieClip = new MovieClip();
            source.addChild(stencil);
            stencil.x = 50;
            stencil.y = 40;
            stencil.z = 100;
            stencil.graphics.beginFill(0xffffff);
            stencil.graphics.drawRect(0, 0, 50, 20);
            stencil.graphics.endFill();
            tile.mask = stencil;

            // EN: Check both visible target and excluded target/mask-only pixels.
            // RU: Проверить видимую цель и исключённые пиксели вне пересечения.
            var target:BitmapData = new BitmapData(64, 64, false, 0x112233);
            target.draw(source);
            trace("mask tutorial|" + (target.getPixel(30, 25) == 0x33aa66) +
                "|" + (target.getPixel(15, 25) == 0x112233) +
                "|" + (target.getPixel(45, 25) == 0x112233));
            addChild(new Bitmap(target));
        }
    }
}
