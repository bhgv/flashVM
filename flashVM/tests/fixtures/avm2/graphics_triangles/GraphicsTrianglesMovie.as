/* Copyright (c) 2026 bhgv
 * EN: Real AS3 triangle drawing, live bitmap, copied UVT, culling and errors.
 * RU: Реальное рисование AS3: живой bitmap, копия UVT, culling и ошибки.
 */
package
{
    import flash.display.MovieClip;
    import flash.display.Shape;
    import flash.display.BitmapData;

    public class GraphicsTrianglesMovie extends MovieClip
    {
        public function GraphicsTrianglesMovie()
        {
            super();
            graphics.beginFill(0x112233);
            graphics.drawRect(0, 0, 320, 240);
            graphics.endFill();

            var tex:BitmapData = new BitmapData(2, 2, false, 0);
            tex.setPixel(0, 0, 0xff0000);
            tex.setPixel(1, 0, 0x00ff00);
            tex.setPixel(0, 1, 0x0000ff);
            tex.setPixel(1, 1, 0xffff00);

            var a:Shape = new Shape();
            addChild(a);
            a.x = 10;
            a.y = 10;
            var xy:Vector.<Number> = Vector.<Number>([0, 0, 80, 0, 0, 80, 80, 80]);
            var indices:Vector.<int> = Vector.<int>([0, 1, 2, 1, 2, 3]);
            var uv:Vector.<Number> = Vector.<Number>([0, 0, 1, 0, 0, 1, 1, 1]);
            var pen:Object = a.graphics;
            trace("triangles reflection", "drawTriangles" in pen, pen.hasOwnProperty("drawTriangles"),
                pen.propertyIsEnumerable("drawTriangles"));
            a.graphics.beginBitmapFill(tex, null, false, false);
            a.graphics.drawTriangles(xy, indices, uv);
            a.graphics.endFill();

            // EN: Vectors are copied, the bitmap remains live until rendering.
            // RU: Векторы копируются; bitmap остаётся живым до отрисовки.
            xy[0] = 999;
            indices[0] = 3;
            uv[0] = 1;
            tex.setPixel(1, 1, 0xeeee00);
            trace("mesh hits", a.hitTestPoint(20, 20, true), a.hitTestPoint(80, 80, true),
                a.hitTestPoint(100, 100, true));

            var b:Shape = new Shape();
            addChild(b);
            b.x = 120;
            b.y = 10;
            b.graphics.beginFill(0x775533);
            b.graphics.drawTriangles(Vector.<Number>([0, 0, 80, 0, 0, 80, 80, 80]),
                Vector.<int>([0, 1, 2, 1, 2, 3]), null, "positive");
            b.graphics.endFill();
            trace("culled", b.hitTestPoint(130, 20, true), b.hitTestPoint(190, 80, true));

            var c:Shape = new Shape();
            addChild(c);
            c.x = 220;
            c.y = 10;
            c.graphics.beginBitmapFill(tex, null, false, false);
            c.graphics.drawTriangles(Vector.<Number>([0, 0, 80, 0, 0, 80]),
                null, Vector.<Number>([0, 0, 1, 1, 0, 2, 0, 1, 4]));
            c.graphics.endFill();

            // EN: Invalid data and an empty index Vector publish no new paint.
            // RU: Некорректный ввод и пустой Vector индексов не дают новой краски.
            b.graphics.beginFill(0xffffff);
            try
            {
                b.graphics.drawTriangles(Vector.<Number>([0, 0, 200, 0, 0, 200]), Vector.<int>([0, 1, 9]));
            }
            catch (e:ArgumentError)
            {
                trace("bad index", e.errorID);
            }
            try
            {
                b.graphics.drawTriangles(Vector.<Number>([0, 0, 200, 0, 0, 200]), null, null, "bad");
            }
            catch (culling:ArgumentError)
            {
                trace("bad culling", culling.errorID);
            }
            b.graphics.drawTriangles(Vector.<Number>([0, 0, 200, 0, 0, 200]), new Vector.<int>());
            trace("preserved", b.hitTestPoint(190, 80, true), b.hitTestPoint(140, 180, true));
        }
    }
}
