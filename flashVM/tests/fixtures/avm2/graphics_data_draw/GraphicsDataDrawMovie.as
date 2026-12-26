/* Copyright (c) 2026 bhgv
 * EN: Draw ordered native records and verify complete rollback on malformed input.
 * RU: Рисовать упорядоченные нативные записи и проверять полный откат при ошибке.
 */
package
{
    import flash.display.GraphicsPath;
    import flash.display.GraphicsTrianglePath;
    import flash.display.GraphicsSolidFill;
    import flash.display.GraphicsEndFill;
    import flash.display.IGraphicsData;
    import flash.display.MovieClip;
    import flash.display.Shape;

    public class GraphicsDataDrawMovie extends MovieClip
    {
        public function GraphicsDataDrawMovie()
        {
            super();
            // EN: Independent opaque pixel reference under the child shape.
            // RU: Независимый непрозрачный эталон пикселей под дочерней фигурой.
            graphics.beginFill(0x112233);
            graphics.drawRect(0, 0, 320, 240);
            graphics.endFill();
            var shape:Shape = new Shape();
            addChild(shape);

            var path:GraphicsPath = new GraphicsPath();
            path.moveTo(0, 0);
            path.lineTo(40, 0);
            path.lineTo(40, 40);
            path.lineTo(0, 40);
            path.lineTo(0, 0);
            var mesh:GraphicsTrianglePath = new GraphicsTrianglePath(
                Vector.<Number>([60, 0, 100, 0, 60, 40]));
            var list:Vector.<IGraphicsData> = new Vector.<IGraphicsData>();
            list.push(new GraphicsSolidFill(0x224466), path,
                new GraphicsSolidFill(0xaa6633), mesh, new GraphicsEndFill());
            shape.graphics.drawGraphicsData(list);
            trace("draw", shape.hitTestPoint(10, 10, true),
                shape.hitTestPoint(65, 5, true), shape.hitTestPoint(95, 35, true));

            // EN: Later modifications must not change previously drawn geometry.
            // RU: Поздние изменения не должны менять уже нарисованную геометрию.
            path.data[0] = 100;
            mesh.vertices[0] = 150;
            trace("copied", shape.hitTestPoint(10, 10, true), shape.hitTestPoint(65, 5, true));

            // EN: Begin with a known active fill; a later invalid record must
            // roll back both the earlier new geometry and fill changes.
            // RU: Начать с известной активной заливки; поздняя неверная запись
            // должна откатить и раннюю новую геометрию, и смену заливки.
            shape.graphics.beginFill(0x113355);
            var candidate:GraphicsTrianglePath = new GraphicsTrianglePath(
                Vector.<Number>([120, 0, 160, 0, 120, 40]));
            var invalid:GraphicsPath = new GraphicsPath(Vector.<int>([99]), new Vector.<Number>());
            list.length = 0;
            list.push(new GraphicsSolidFill(0xff0000), candidate, new GraphicsEndFill(), invalid);
            try
            {
                shape.graphics.drawGraphicsData(list);
            }
            catch (e:ArgumentError)
            {
                trace("rejected", e.errorID);
            }
            shape.graphics.drawRect(180, 0, 20, 20);
            shape.graphics.endFill();
            trace("rollback", shape.hitTestPoint(125, 5, true),
                shape.hitTestPoint(185, 5, true), shape.hitTestPoint(10, 10, true));

            list.length = 0;
            list.push(null);
            try
            {
                shape.graphics.drawGraphicsData(list);
            }
            catch (bad:ArgumentError)
            {
                trace("null record", bad.errorID);
            }
            list.length = 0;
            list.push(new GraphicsTrianglePath(), new GraphicsPath());
            shape.graphics.drawGraphicsData(list);
            trace("empty", shape.hitTestPoint(125, 5, true));
        }
    }
}
