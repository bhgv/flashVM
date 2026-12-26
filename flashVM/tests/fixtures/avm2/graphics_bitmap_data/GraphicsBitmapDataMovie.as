/* Copyright (c) 2026 bhgv
 * EN: Verify live bitmap/matrix record fields, copied paint and batch rollback.
 * RU: Проверить живые поля bitmap/matrix, копию paint и откат пакета.
 */
package
{
    import flash.display.MovieClip;
    import flash.display.Shape;
    import flash.display.BitmapData;
    import flash.display.GraphicsBitmapFill;
    import flash.display.GraphicsTrianglePath;
    import flash.display.GraphicsPath;
    import flash.display.GraphicsEndFill;
    import flash.display.GraphicsSolidFill;
    import flash.display.IGraphicsData;
    import flash.display.IGraphicsFill;
    import flash.geom.Matrix;

    public class GraphicsBitmapDataMovie extends MovieClip
    {
        public function GraphicsBitmapDataMovie()
        {
            super();
            graphics.beginFill(0x112233);
            graphics.drawRect(0, 0, 320, 240);
            graphics.endFill();

            var empty:GraphicsBitmapFill = new GraphicsBitmapFill();
            trace("defaults", empty.bitmapData === null, empty.matrix === null,
                empty.repeat, empty.smooth, empty is IGraphicsFill, empty is IGraphicsData);
            var tex:BitmapData = new BitmapData(2, 2, false, 0);
            tex.setPixel(0, 0, 0xff0000);
            tex.setPixel(1, 0, 0x00ff00);
            tex.setPixel(0, 1, 0x0000ff);
            tex.setPixel(1, 1, 0xffff00);

            var matrix:Matrix = new Matrix(20, 0, 0, 20, 0, 0);
            var bitmap:GraphicsBitmapFill = new GraphicsBitmapFill(tex, matrix, false, false);
            trace("identity", bitmap.bitmapData === tex, bitmap.matrix === matrix, bitmap.repeat, bitmap.smooth);
            var list:Vector.<IGraphicsData> = new Vector.<IGraphicsData>();
            var path:GraphicsPath = new GraphicsPath();
            path.moveTo(0, 0);
            path.lineTo(40, 0);
            path.lineTo(40, 40);
            path.lineTo(0, 40);
            path.lineTo(0, 0);
            list.push(bitmap, path, new GraphicsEndFill());
            var a:Shape = new Shape();
            addChild(a);
            a.x = 10;
            a.y = 10;
            a.graphics.drawGraphicsData(list);

            // EN: The retained paint copied the affine matrix, but observes the pixels.
            // RU: Сохраняемый paint скопировал матрицу, но видит изменения пикселей.
            matrix.a = 100;
            matrix.d = 100;
            tex.setPixel(1, 1, 0xeeee00);
            trace("live fields", bitmap.matrix.a, bitmap.bitmapData.getPixel(1, 1));
            trace("path hits", a.hitTestPoint(15, 15, true), a.hitTestPoint(45, 45, true),
                a.hitTestPoint(60, 60, true));

            var b:Shape = new Shape();
            addChild(b);
            b.x = 80;
            b.y = 10;
            var mesh:GraphicsTrianglePath = new GraphicsTrianglePath(
                Vector.<Number>([0, 0, 80, 0, 0, 80, 80, 80]),
                Vector.<int>([0, 1, 2, 1, 2, 3]),
                Vector.<Number>([0, 0, 1, 0, 0, 1, 1, 1]));
            list.length = 0;
            list.push(bitmap, mesh, new GraphicsEndFill());
            b.graphics.drawGraphicsData(list);
            trace("mesh hits", b.hitTestPoint(85, 15, true), b.hitTestPoint(150, 80, true),
                b.hitTestPoint(165, 90, true));

            // EN: A matrix singular at draw time rejects the whole batch.
            // RU: Сингулярная матрица в момент рисования отклоняет весь пакет.
            var bad:GraphicsBitmapFill = new GraphicsBitmapFill(tex, new Matrix(0, 0, 0, 0));
            list.length = 0;
            list.push(new GraphicsSolidFill(0xff0000),
                new GraphicsTrianglePath(Vector.<Number>([180, 0, 220, 0, 180, 40])), bad);
            try
            {
                b.graphics.drawGraphicsData(list);
            }
            catch (e:ArgumentError)
            {
                trace("singular", e.errorID);
            }
            trace("rollback", b.hitTestPoint(265, 15, true));

            bitmap.bitmapData = null;
            bitmap.matrix = null;
            bitmap.repeat = true;
            bitmap.smooth = true;
            trace("updated", bitmap.bitmapData === null, bitmap.matrix === null, bitmap.repeat, bitmap.smooth);
        }
    }
}
