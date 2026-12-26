/* Copyright (c) 2026 bhgv
 * EN: Real SWF10 normal bitmap/gradient contours under Matrix3D and masks.
 * RU: Реальный SWF10: обычные bitmap/gradient-контура под Matrix3D и масками.
 */
package
{
    import flash.display.MovieClip;
    import flash.display.BitmapData;
    import flash.filters.ColorMatrixFilter;
    import flash.geom.Matrix;
    import flash.geom.Matrix3D;
    import flash.geom.PerspectiveProjection;
    import flash.geom.Point;

    public class GraphicsProjectivePaintMovie extends MovieClip
    {
        public function GraphicsProjectivePaintMovie()
        {
            super();
            graphics.beginFill(0x112233);
            graphics.drawRect(0, 0, 320, 240);
            graphics.endFill();

            var tex:BitmapData = new BitmapData(2, 2, false, 0xff0000);
            tex.setPixel(1, 0, 0x00ff00);
            tex.setPixel(0, 1, 0x0000ff);
            tex.setPixel(1, 1, 0xffee00);

            // EN: Ordinary bitmap style maps texture pixels to local pixels.
            // RU: Обычный bitmap-стиль переводит пиксели текстуры в локальные.
            var square:MovieClip = new MovieClip();
            addChild(square);
            tilt(square, 30, 20);
            square.graphics.beginBitmapFill(tex, new Matrix(40, 0, 0, 40, 0, 0), false, false);
            square.graphics.drawPath(Vector.<int>([1,2,2,2,2,1,2,2,2,2]),
                Vector.<Number>([0,0,80,0,80,80,0,80,0,0,8,8,16,8,16,16,8,16,8,8]),
                "evenOdd");
            square.graphics.endFill();

            // EN: A separate mask clips the projected path after sampling.
            // RU: Отдельная маска обрезает проецируемый контур после выборки.
            var maskClip:MovieClip = new MovieClip();
            addChild(maskClip);
            maskClip.graphics.beginFill(0xffffff);
            maskClip.graphics.drawRect(36, 24, 35, 67);
            maskClip.graphics.endFill();
            square.mask = maskClip;

            // EN: Gradient's local midpoint is x=40, not the midpoint of the
            // projected screen extent. Hard color stops distinguish the two.
            // RU: Локальная середина градиента x=40, не середина проекции.
            // Резкая граница цветов различает эти варианты.
            var ramp:MovieClip = new MovieClip();
            addChild(ramp);
            tilt(ramp, 130, 20);
            var matrix:Matrix = new Matrix();
            matrix.createGradientBox(80, 80, 0, 0, 0);
            ramp.graphics.beginGradientFill("linear", [0xff0000,0xff0000,0x0000ff,0x0000ff],
                [1,1,1,1], [0,127,128,255], matrix, "pad", "rgb", 0);
            ramp.graphics.drawRect(0, 0, 80, 80);
            ramp.graphics.endFill();
            // EN: Swap red/green in a filtered layer; replay may crop its device origin.
            // RU: Поменять красный/зелёный в слое с фильтром; replay может сдвинуть начало.
            var filter:ColorMatrixFilter = new ColorMatrixFilter([
                0,1,0,0,0, 1,0,0,0,0, 0,0,1,0,0, 0,0,0,1,0
            ]);
            var filters:Array = [filter];
            ramp.filters = filters;
            filters.pop();
            filter.matrix = [1,0,0,0,0, 0,1,0,0,0, 0,0,1,0,0, 0,0,0,1,0];
            trace("filter snapshot " + (ramp.cacheAsBitmap && ramp.filters.length == 1 &&
                ramp.filters[0] !== filter && ramp.filters[0].matrix[1] == 1));

            // EN: Near crossing: orange bitmap without UVT, ordinary matrix.
            // RU: Near-пересечение: оранжевый bitmap без UVT, обычная матрица.
            var crossing:MovieClip = new MovieClip();
            addChild(crossing);
            camera(crossing);
            crossing.transform.matrix3D = new Matrix3D(Vector.<Number>([
                250,200,250,0, 0,1,0,0, 0,0,1,0, 20,0,-250,1
            ]));
            var orange:BitmapData = new BitmapData(1, 1, false, 0xff8800);
            crossing.graphics.beginBitmapFill(orange);
            crossing.graphics.drawRect(-1, -20, 5, 40);
            crossing.graphics.endFill();

            // EN: Hidden ordinary gradient must not appear through a stale 2D transform.
            // RU: Скрытый обычный градиент не должен появиться через старый 2D transform.
            var hidden:MovieClip = new MovieClip();
            addChild(hidden);
            camera(hidden);
            hidden.transform.matrix3D = new Matrix3D(Vector.<Number>([
                1,0,0,0, 0,1,0,0, 0,0,1,0, 200,20,-500,1
            ]));
            hidden.graphics.beginGradientFill("linear", [0xffffff,0xffffff], [1,1], [0,255], matrix);
            hidden.graphics.drawRect(0, 0, 40, 40);
            hidden.graphics.endFill();

            trace("projective paint ready");
        }

        // EN: Fixed focal length and origin. / RU: Фиксированный фокус и начало.
        private function camera(clip:MovieClip):void
        {
            clip.transform.perspectiveProjection = new PerspectiveProjection();
            var p:PerspectiveProjection = clip.transform.perspectiveProjection;
            p.focalLength = 250;
            p.projectionCenter = new Point(0, 0);
        }

        // EN: Preserve the projected offset when depth rises with x.
        // RU: Сохранить смещение проекции при росте глубины с x.
        private function tilt(clip:MovieClip, x:Number, y:Number):void
        {
            camera(clip);
            clip.transform.matrix3D = new Matrix3D(Vector.<Number>([
                1 + x / 100, y / 100, 2.5, 0,
                0, 1, 0, 0, 0, 0, 1, 0, x, y, 0, 1
            ]));
        }
    }
}
