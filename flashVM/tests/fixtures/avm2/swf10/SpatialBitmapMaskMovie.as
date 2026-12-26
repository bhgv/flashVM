/* Copyright (c) 2026 bhgv
 * EN: Check source-root projection of script mask groups, including detachment.
 * RU: Проверить проекцию script mask в базисе источника, включая отсоединение.
 */
package
{
    import flash.display.BitmapData;
    import flash.display.MovieClip;
    import flash.geom.Matrix;
    import flash.geom.Matrix3D;
    import flash.geom.PerspectiveProjection;
    import flash.geom.Point;

    public class SpatialBitmapMaskMovie extends MovieClip
    {

        // EN: Build a singular drawing root with independently projected target and mask.
        // RU: Создать вырожденный корень с независимо проецируемыми целью и маской.
        public function SpatialBitmapMaskMovie()
        {
            super();
            var source:MovieClip = new MovieClip();
            addChild(source);
            source.transform.matrix3D = new Matrix3D(Vector.<Number>([
                0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 200, 200, 0, 1
            ]));
            source.transform.perspectiveProjection = new PerspectiveProjection();
            var camera:PerspectiveProjection = source.transform.perspectiveProjection;
            camera.focalLength = 100;
            camera.projectionCenter = new Point(0, 0);

            // EN: Target projects to (20,10)..(60,40).
            // RU: Цель проецируется в (20,10)..(60,40).
            var target:MovieClip = new MovieClip();
            source.addChild(target);
            target.x = 40;
            target.y = 20;
            target.z = 100;
            box(target, 0x22aa44, 80, 60);

            // EN: Mask parent supplies depth; its child projects to (30,20)..(80,30).
            // RU: Родитель маски задаёт глубину; потомок проецируется в (30,20)..(80,30).
            var holder:MovieClip = new MovieClip();
            source.addChild(holder);
            holder.x = 40;
            holder.y = 20;
            holder.z = 100;
            var stencil:MovieClip = new MovieClip();
            holder.addChild(stencil);
            stencil.x = 20;
            stencil.y = 20;
            box(stencil, 0xff0000, 100, 20);
            target.mask = stencil;

            // EN: Caller matrix maps intersection to (65,27)..(125,37).
            // RU: Матрица вызова отображает пересечение в (65,27)..(125,37).
            var view:Matrix = new Matrix(2, 0, 0, 1, 5, 7);
            var first:BitmapData = new BitmapData(180, 90, false, 0x112233);
            first.draw(source, view);
            trace("mask attached|" + (first.getPixel(85, 31) == 0x22aa44) +
                "|" + (first.getPixel(55, 31) == 0x112233) +
                "|" + (first.getPixel(85, 22) == 0x112233) +
                "|" + (first.getPixel(140, 31) == 0x112233));
            removeChild(source);
            var second:BitmapData = new BitmapData(180, 90, false, 0x112233);
            second.draw(source, view);
            trace("mask detached|" + (second.getPixel(85, 31) == 0x22aa44) +
                "|" + (second.getPixel(55, 31) == 0x112233) +
                "|" + (second.getPixel(140, 31) == 0x112233));

            // EN: Removing the association restores target paint and the stencil's own display.
            // RU: Снятие связи возвращает заливку цели и видимость самой маски.
            target.mask = null;
            var third:BitmapData = new BitmapData(180, 90, false, 0x112233);
            third.draw(source, view);
            trace("mask cleared|" + (third.getPixel(55, 31) == 0x22aa44) +
                "|" + (third.getPixel(140, 31) == 0xff0000));
        }


        // EN: Fill the supplied clip with a local rectangle of given RGB and pixel dimensions.
        // RU: Залить локальный прямоугольник clip с заданным RGB и размерами в пикселях.
        private function box(clip:MovieClip, color:uint, width:Number, height:Number):void
        {
            clip.graphics.beginFill(color);
            clip.graphics.drawRect(0, 0, width, height);
            clip.graphics.endFill();
        }
    }
}
