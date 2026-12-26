/* Copyright (c) 2026 bhgv
 * EN: Verify exact native graphics-data objects and marker Vector types.
 * RU: Проверить точные нативные графические объекты и типы Vector маркеров.
 */
package
{
    import flash.display.GraphicsPath;
    import flash.display.GraphicsTrianglePath;
    import flash.display.GraphicsSolidFill;
    import flash.display.GraphicsEndFill;
    import flash.display.IGraphicsData;
    import flash.display.IGraphicsPath;
    import flash.display.IGraphicsFill;
    import flash.display.MovieClip;
    import flash.display.Shape;
    import flash.utils.getQualifiedClassName;

    public class GraphicsDataObjectsMovie extends MovieClip
    {
        public function GraphicsDataObjectsMovie()
        {
            super();
            var empty:GraphicsTrianglePath = new GraphicsTrianglePath();
            trace("defaults", empty.vertices === null, empty.indices === null,
                empty.uvtData === null, empty.culling);
            var vertices:Vector.<Number> = Vector.<Number>([0, 0, 40, 0, 0, 40]);
            var indices:Vector.<int> = Vector.<int>([0, 1, 2]);
            var mesh:GraphicsTrianglePath = new GraphicsTrianglePath(vertices, indices);
            trace("identity", mesh.vertices === vertices, mesh.indices === indices);
            mesh.culling = "positive";
            try
            {
                mesh.culling = "invalid";
            }
            catch (e:ArgumentError)
            {
                trace("culling error", e.errorID);
            }
            trace("culling", mesh.culling);
            mesh.culling = "none";

            var path:GraphicsPath = new GraphicsPath();
            var solid:GraphicsSolidFill = new GraphicsSolidFill();
            var end:GraphicsEndFill = new GraphicsEndFill();
            trace("solid defaults", solid.color, solid.alpha);
            solid.color = 0x112233;
            solid.alpha = 0.5;
            trace("solid", solid.color, solid.alpha);
            trace("interfaces", path is IGraphicsData, mesh is IGraphicsPath,
                solid is IGraphicsFill, end is IGraphicsData, solid is IGraphicsPath);
            trace("own", mesh.hasOwnProperty("vertices"), mesh.propertyIsEnumerable("vertices"));

            // EN: Each Vector has its own exact interface element type.
            // RU: У каждого Vector свой точный интерфейсный тип элементов.
            var all:Vector.<IGraphicsData> = new Vector.<IGraphicsData>();
            var paths:Vector.<IGraphicsPath> = new Vector.<IGraphicsPath>();
            var fills:Vector.<IGraphicsFill> = new Vector.<IGraphicsFill>(1);
            all.push(path, mesh, solid, end);
            paths.push(path, mesh);
            trace("vectors", all.length, paths.length, fills[0] === null);
            fills[0] = solid;
            fills.push(end);
            trace("items", all[1] === mesh, paths[0] === path, fills[1] === end);
            trace("vector class", getQualifiedClassName(all));
            var dynamicList:Object = all;
            try
            {
                dynamicList.push({});
            }
            catch (wrong:TypeError)
            {
                trace("wrong type", wrong.errorID);
            }
            trace("preserved", all.length);

            // EN: Draw using the existing native triangle and fill bridges.
            // RU: Рисовать через уже существующие нативные мосты mesh и заливки.
            var shape:Shape = new Shape();
            addChild(shape);
            shape.graphics.beginFill(solid.color, solid.alpha);
            shape.graphics.drawTriangles(mesh.vertices, mesh.indices, mesh.uvtData, mesh.culling);
            shape.graphics.endFill();
            trace("shape", shape.hitTestPoint(5, 5, true), shape.hitTestPoint(39, 39, true));
        }
    }
}
