/* Copyright (c) 2026 bhgv
 * EN: Project normal-width solid, gradient and retained bitmap stroke areas.
 * RU: Проецировать покрытия solid, gradient и сохранённых bitmap-обводок normal.
 */
package
{
    import flash.display.MovieClip;
    import flash.display.BitmapData;
    import flash.display.GraphicsBitmapFill;
    import flash.display.GraphicsPath;
    import flash.display.GraphicsStroke;
    import flash.display.IGraphicsData;
    import flash.geom.Matrix;
    import flash.geom.Matrix3D;
    import flash.geom.PerspectiveProjection;
    import flash.geom.Point;

    public class GraphicsProjectiveStrokeMovie extends MovieClip
    {
        public function GraphicsProjectiveStrokeMovie()
        {
            super();
            graphics.beginFill(0x112233);
            graphics.drawRect(0, 0, 320, 240);
            graphics.endFill();

            // EN: Same local width gets thinner with depth; square caps project too.
            // RU: Локальная толщина убывает с глубиной; квадратные торцы проецируются.
            var solid:MovieClip = new MovieClip();
            addChild(solid);
            tilt(solid, 24, 30);
            solid.graphics.lineStyle(12, 0xff0000, 1, false, "normal", "square", "round");
            solid.graphics.moveTo(0, 0);
            solid.graphics.lineTo(80, 0);

            var ramp:MovieClip = new MovieClip();
            addChild(ramp);
            tilt(ramp, 24, 80);
            var matrix:Matrix = new Matrix();
            matrix.createGradientBox(80, 20, 0, 0, -10);
            ramp.graphics.lineStyle(12, 0, 1, false, "normal", "none");
            ramp.graphics.lineGradientStyle("linear", [0xff0000,0xff0000,0x0000ff,0x0000ff],
                [1,1,1,1], [0,127,128,255], matrix);
            ramp.graphics.moveTo(0, 0);
            ramp.graphics.lineTo(80, 0);

            // EN: Retained stroke must pick its bitmap descriptor, not a fill.
            // RU: Сохраняемая обводка выбирает свой bitmap, не обычную заливку.
            var tex:BitmapData = new BitmapData(2, 1, false, 0x00eeee);
            tex.setPixel(1, 0, 0xee00ee);
            var bitmap:MovieClip = new MovieClip();
            addChild(bitmap);
            tilt(bitmap, 100, 30);
            var style:GraphicsBitmapFill = new GraphicsBitmapFill(tex, new Matrix(40,0,0,20,0,-10), false, false);
            var stroke:GraphicsStroke = new GraphicsStroke(12, false, "normal", "none", "miter", 3, style);
            var path:GraphicsPath = new GraphicsPath();
            path.moveTo(0, 0);
            path.lineTo(80, 0);
            bitmap.graphics.drawGraphicsData(Vector.<IGraphicsData>([stroke, path]));
            style.bitmapData = null;

            // EN: Area union should apply half alpha once on a self-overlap.
            // RU: В объединении покрытия alpha 0.5 применяется один раз.
            var overlap:MovieClip = new MovieClip();
            addChild(overlap);
            tilt(overlap, 100, 80);
            overlap.graphics.lineStyle(12, 0xff0000, 0.5, false, "normal", "none", "round");
            overlap.graphics.moveTo(0, 0);
            overlap.graphics.lineTo(80, 0);
            overlap.graphics.lineTo(20, 0);

            // EN: The original rectangular coverage crosses the camera plane.
            // RU: Исходное прямоугольное покрытие пересекает плоскость камеры.
            var crossing:MovieClip = new MovieClip();
            addChild(crossing);
            camera(crossing, 250);
            crossing.transform.matrix3D = new Matrix3D(Vector.<Number>([
                250,200,250,0, 0,1,0,0, 0,0,1,0, 20,0,-250,1
            ]));
            crossing.graphics.lineStyle(40, 0xff8800, 1, false, "normal", "none");
            crossing.graphics.moveTo(-1, 0);
            crossing.graphics.lineTo(4, 0);

            // EN: A hidden stroke must not be visible at its old affine position.
            // RU: Скрытая обводка не должна появляться в старых affine-координатах.
            var hidden:MovieClip = new MovieClip();
            addChild(hidden);
            camera(hidden, 100);
            hidden.transform.matrix3D = new Matrix3D(Vector.<Number>([
                1,0,0,0, 0,1,0,0, 0,0,1,0, 200,50,-150,1
            ]));
            hidden.graphics.lineStyle(20, 0xffffff);
            hidden.graphics.moveTo(0,0);
            hidden.graphics.lineTo(80,0);
            // EN: Screen width is constant even though the centerline is projected.
            // RU: Экранная толщина постоянна при перспективной оси.
            var screen:MovieClip = new MovieClip();
            addChild(screen);
            tilt(screen, 24, 130);
            screen.graphics.lineStyle(12, 0x00ff00, 1, false, "none", "none");
            screen.graphics.moveTo(0,0);
            screen.graphics.lineTo(80,0);

            // EN: A hidden hairline must not leak into its old affine position.
            // RU: Скрытая hairline не должна появиться в прежней affine-позиции.
            hidden.graphics.lineStyle(0, 0xffffff);
            hidden.graphics.moveTo(0,20);
            hidden.graphics.lineTo(80,20);
            // EN: A visible hairline covers one Stage pixel for hit testing.
            // RU: Видимая hairline при hit test покрывает один пиксель сцены.
            var hair:MovieClip = new MovieClip();
            addChild(hair);
            tilt(hair, 170, 110);
            hair.graphics.lineStyle(0, 0xffffff, 1, false, "normal", "none");
            hair.graphics.moveTo(0,0);
            hair.graphics.lineTo(80,0);
            trace("screen hits|" + screen.hitTestPoint(64,134,true) + "|" +
                screen.hitTestPoint(64,138,true) + "|" + hair.hitTestPoint(180,110.2,true) +
                "|" + hair.hitTestPoint(180,110.8,true) + "|" + hidden.hitTestPoint(220,70,true));
            trace("projective stroke ready");
        }

        private function camera(clip:MovieClip, focal:Number):void
        {
            clip.transform.perspectiveProjection = new PerspectiveProjection();
            var p:PerspectiveProjection = clip.transform.perspectiveProjection;
            p.focalLength = focal;
            p.projectionCenter = new Point(0, 0);
        }

        // EN: Stage coordinates are origin + local/(1+x/100).
        // RU: Координаты сцены равны origin + local/(1+x/100).
        private function tilt(clip:MovieClip, x:Number, y:Number):void
        {
            camera(clip, 100);
            clip.transform.matrix3D = new Matrix3D(Vector.<Number>([
                1 + x/100,y/100,1,0, 0,1,0,0, 0,0,1,0, x,y,0,1
            ]));
        }
    }
}
