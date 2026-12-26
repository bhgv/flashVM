/* Copyright (c) 2026 bhgv
 * EN: Real SWF10 texture mapping under a Matrix3D, mask and near-plane clipping.
 * RU: Реальный SWF10: текстура под Matrix3D, маска и отсечение около камеры.
 */
package
{
    import flash.display.MovieClip;
    import flash.display.BitmapData;
    import flash.display.GraphicsBitmapFill;
    import flash.display.GraphicsTrianglePath;
    import flash.display.GraphicsEndFill;
    import flash.display.IGraphicsData;
    import flash.geom.Matrix3D;
    import flash.geom.PerspectiveProjection;
    import flash.geom.Point;

    public class GraphicsProjectiveMeshMovie extends MovieClip
    {
        public function GraphicsProjectiveMeshMovie()
        {
            super();
            graphics.beginFill(0x112233);
            graphics.drawRect(0, 0, 320, 240);
            graphics.endFill();

            var tex:BitmapData = new BitmapData(2, 2, false, 0xff0000);
            tex.setPixel(1, 0, 0x00ff00);
            tex.setPixel(0, 1, 0x0000ff);
            tex.setPixel(1, 1, 0xeeee00);
            // EN: Stage (30+x/(1+x/100),20+y/(1+x/100)).
            // RU: Сцена (30+x/(1+x/100),20+y/(1+x/100)).
            var square:MovieClip = new MovieClip();
            addChild(square);
            tilt(square, 30, 20);
            var vertices:Vector.<Number> = Vector.<Number>([0, 0, 80, 0, 0, 80, 80, 80]);
            var indices:Vector.<int> = Vector.<int>([0, 1, 2, 1, 3, 2]);
            var uv:Vector.<Number> = Vector.<Number>([0, 0, 1, 0, 0, 1, 1, 1]);
            var records:Vector.<IGraphicsData> = new Vector.<IGraphicsData>();
            records.push(new GraphicsBitmapFill(tex, null, false, false),
                new GraphicsTrianglePath(vertices, indices, uv), new GraphicsEndFill());
            square.graphics.drawGraphicsData(records);
            uv[0] = 50; // EN: Retained mesh ignores edits. / RU: Сохранённый mesh не меняется.

            // EN: The independently located solid mask clips the projected texture.
            // RU: Независимая одноцветная маска отсекает проецируемую текстуру.
            var maskClip:MovieClip = new MovieClip();
            addChild(maskClip);
            maskClip.graphics.beginFill(0xffffff);
            maskClip.graphics.drawRect(36, 24, 35, 67);
            maskClip.graphics.endFill();
            square.mask = maskClip;

            // EN: UVT has an additional local rational weight distinct from world depth.
            // RU: UVT имеет дополнительный локальный рациональный вес, отличный от глубины мира.
            var weighted:MovieClip = new MovieClip();
            addChild(weighted);
            tilt(weighted, 130, 20);
            weighted.graphics.beginBitmapFill(tex, null, false, false);
            weighted.graphics.drawTriangles(Vector.<Number>([0, 0, 80, 0, 0, 80]), null,
                Vector.<Number>([0, 0, 1, 1, 0, 2, 0, 1, 4]));
            weighted.graphics.endFill();

            // EN: Matrix crosses the eye; the visible orange area is viewport-clipped.
            // RU: Матрица пересекает глаз; видимая оранжевая область отсекается viewport.
            var crossing:MovieClip = new MovieClip();
            addChild(crossing);
            camera(crossing);
            crossing.transform.matrix3D = new Matrix3D(Vector.<Number>([
                250, 200, 250, 0,
                0, 1, 0, 0,
                0, 0, 1, 0,
                20, 0, -250, 1
            ]));
            var orange:BitmapData = new BitmapData(2, 2, false, 0xff8800);
            crossing.graphics.beginBitmapFill(orange, null, false, false);
            crossing.graphics.drawTriangles(Vector.<Number>([-1, -20, 4, -20, -1, 20, 4, 20]),
                indices, Vector.<Number>([0, 0, 1, 0, 0, 1, 1, 1]));
            crossing.graphics.endFill();

            // EN: No stale affine rectangle should appear behind the eye.
            // RU: За глазом не должно появиться старого affine-прямоугольника.
            var hidden:MovieClip = new MovieClip();
            addChild(hidden);
            camera(hidden);
            hidden.transform.matrix3D = new Matrix3D(Vector.<Number>([
                1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 200, 20, -500, 1
            ]));
            hidden.graphics.beginBitmapFill(orange);
            hidden.graphics.drawTriangles(Vector.<Number>([0, 0, 40, 0, 0, 40]), null,
                Vector.<Number>([0, 0, 1, 0, 0, 1]));
            hidden.graphics.endFill();

            // EN: Texture remains live; modify one retained quadrant before rendering.
            // RU: Текстура живая; изменить сохранённый квадрант до отрисовки.
            tex.setPixel(1, 1, 0xffee00);
            trace("projective mesh ready");
        }

        // EN: Fixed logical focal length and projection center.
        // RU: Фиксированный логический фокус и центр проекции.
        private function camera(clip:MovieClip):void
        {
            clip.transform.perspectiveProjection = new PerspectiveProjection();
            var p:PerspectiveProjection = clip.transform.perspectiveProjection;
            p.focalLength = 250;
            p.projectionCenter = new Point(0, 0);
        }

        // EN: Compose translation with depth so its projected offset stays constant.
        // RU: Объединить перенос с глубиной, чтобы проецируемое смещение постоянно.
        private function tilt(clip:MovieClip, x:Number, y:Number):void
        {
            camera(clip);
            clip.transform.matrix3D = new Matrix3D(Vector.<Number>([
                1 + x / 100, y / 100, 2.5, 0,
                0, 1, 0, 0,
                0, 0, 1, 0,
                x, y, 0, 1
            ]));
        }
    }
}
