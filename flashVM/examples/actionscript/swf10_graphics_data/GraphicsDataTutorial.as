/* Copyright (c) 2026 bhgv
 * EN: Keep a typed list of graphics-data records and render through existing APIs.
 * RU: Удержать типизированный список графических записей и отобразить через готовые API.
 */
package
{
    import flash.display.GraphicsTrianglePath;
    import flash.display.GraphicsSolidFill;
    import flash.display.GraphicsEndFill;
    import flash.display.IGraphicsData;
    import flash.display.MovieClip;
    import flash.display.Shape;

    public class GraphicsDataTutorial extends MovieClip
    {
        public function GraphicsDataTutorial()
        {
            super();

            // EN: The original typed coordinates remain live in the mesh record.
            // RU: Исходные типизированные координаты остаются живыми в записи mesh.
            var vertices:Vector.<Number> = Vector.<Number>([0, 0, 30, 0, 0, 30]);
            var mesh:GraphicsTrianglePath = new GraphicsTrianglePath(vertices);
            var fill:GraphicsSolidFill = new GraphicsSolidFill(0x224466, 1);
            var list:Vector.<IGraphicsData> = new Vector.<IGraphicsData>();
            list.push(fill, mesh, new GraphicsEndFill());
            trace("list", list.length, list[1] === mesh, mesh.vertices === vertices);

            // EN: Render by passing typed record fields into the checked mesh API.
            // RU: Передать типизированные поля записей в проверяемый API mesh.
            var shape:Shape = new Shape();
            addChild(shape);
            shape.graphics.beginFill(fill.color, fill.alpha);
            shape.graphics.drawTriangles(mesh.vertices, mesh.indices, mesh.uvtData, mesh.culling);
            shape.graphics.endFill();
            trace("hit", shape.hitTestPoint(5, 5, true), shape.hitTestPoint(25, 25, true));
        }
    }
}
