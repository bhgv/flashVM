/* Copyright (c) 2026 bhgv
 * EN: Draw a spatial descendant into a bitmap independent of its Stage placement.
 * RU: Нарисовать пространственного потомка в bitmap независимо от его размещения на Stage.
 */
package
{
    import flash.display.Bitmap;
    import flash.display.BitmapData;
    import flash.display.MovieClip;
    import flash.geom.Matrix;
    import flash.geom.PerspectiveProjection;
    import flash.geom.Point;

    public class SpatialBitmapDrawTutorial extends MovieClip
    {

        // EN: Build a source subtree, draw it into an owned bitmap and display the result.
        // RU: Создать поддерево, нарисовать его в собственный bitmap и показать результат.
        public function SpatialBitmapDrawTutorial()
        {
            super();

            // EN: Draw ignores the source placement; the local camera remains available.
            // RU: draw игнорирует положение источника; локальная камера остаётся доступной.
            var source:MovieClip = new MovieClip();
            source.x = 200;
            source.transform.perspectiveProjection = new PerspectiveProjection();
            var view:PerspectiveProjection = source.transform.perspectiveProjection;
            view.focalLength = 100;
            view.projectionCenter = new Point(0, 0);

            // EN: At depth 100 and focal length 100, local XY is halved.
            // RU: При глубине и фокусе 100 локальные XY уменьшаются вдвое.
            var panel:MovieClip = new MovieClip();
            source.addChild(panel);
            panel.x = 20;
            panel.y = 20;
            panel.z = 100;
            panel.graphics.beginFill(0x33aa66);
            panel.graphics.drawRect(0, 0, 40, 40);
            panel.graphics.endFill();

            // EN: Translate the projected rectangle (10,10)..(30,30) by (5,8).
            // RU: Сдвинуть проецированный прямоугольник (10,10)..(30,30) на (5,8).
            var target:BitmapData = new BitmapData(60, 60, false, 0x112233);
            target.draw(source, new Matrix(1, 0, 0, 1, 5, 8));
            trace("bitmap tutorial|" + (target.getPixel(20, 25) == 0x33aa66) +
                "|" + (target.getPixel(45, 25) == 0x112233));

            // EN: The display Bitmap retains target; do not dispose while it is displayed.
            // RU: Display Bitmap удерживает target; не вызывать dispose до окончания показа.
            addChild(new Bitmap(target));
        }
    }
}
