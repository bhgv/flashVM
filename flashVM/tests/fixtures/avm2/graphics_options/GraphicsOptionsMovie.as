/* Copyright (c) 2026 bhgv
 * EN: Resolve Graphics option tokens, immutable fields and native method use.
 * RU: Разрешить классы параметров Graphics, константы и вызов нативных методов.
 */
package
{
    import flash.display.MovieClip;
    import flash.display.Shape;
    import flash.display.GraphicsPathCommand;
    import flash.display.GraphicsPathWinding;
    import flash.display.TriangleCulling;
    import flash.utils.getDefinitionByName;
    import flash.utils.getQualifiedClassName;
    import flash.system.ApplicationDomain;

    public class GraphicsOptionsMovie extends MovieClip
    {
        public function GraphicsOptionsMovie()
        {
            super();
            // EN: Use Object receivers to prevent compile-time constant folding.
            // RU: Получатели Object предотвращают свёртку констант компилятором.
            var commands:Object = GraphicsPathCommand;
            var winding:Object = GraphicsPathWinding;
            var culling:Object = TriangleCulling;
            trace("commands", commands.NO_OP, commands.MOVE_TO, commands.LINE_TO, commands.CURVE_TO,
                commands.WIDE_MOVE_TO, commands.WIDE_LINE_TO);
            trace("winding", winding.EVEN_ODD, winding.NON_ZERO);
            trace("culling", culling.NONE, culling.POSITIVE, culling.NEGATIVE);
            trace("identity", commands === getDefinitionByName("flash.display::GraphicsPathCommand"),
                winding === getDefinitionByName("flash.display.GraphicsPathWinding"),
                culling === getDefinitionByName("flash.display::TriangleCulling"));
            trace("defined", ApplicationDomain.currentDomain.hasDefinition("flash.display.GraphicsPathCommand"),
                ApplicationDomain.currentDomain.hasDefinition("flash.display.GraphicsPathWinding"),
                ApplicationDomain.currentDomain.hasDefinition("flash.display.TriangleCulling"));
            trace("qualified", getQualifiedClassName(commands), getQualifiedClassName(culling));
            trace("presence", "NO_OP" in commands, "CUBIC_CURVE_TO" in commands);
            trace("own", commands.hasOwnProperty("NO_OP"));
            trace("enumerable", commands.propertyIsEnumerable("NO_OP"));
            try
            {
                commands.NO_OP = 42;
            }
            catch (e:ReferenceError)
            {
                trace("read only", e.errorID);
            }
            trace("preserved", commands.NO_OP);

            // EN: Consume the constants through both native Graphics bridges.
            // RU: Использовать константы через оба нативных моста Graphics.
            var path:Shape = new Shape();
            addChild(path);
            path.graphics.beginFill(0x224466);
            path.graphics.drawPath(Vector.<int>([commands.MOVE_TO, commands.LINE_TO, commands.LINE_TO,
                commands.LINE_TO]), Vector.<Number>([0, 0, 40, 0, 0, 40, 0, 0]), winding.NON_ZERO);
            path.graphics.endFill();
            var mesh:Shape = new Shape();
            addChild(mesh);
            mesh.x = 50;
            mesh.graphics.beginFill(0x446622);
            mesh.graphics.drawTriangles(Vector.<Number>([0, 0, 40, 0, 0, 40]), null, null, culling.POSITIVE);
            mesh.graphics.endFill();
            trace("shapes", path.hitTestPoint(5, 5, true), mesh.hitTestPoint(55, 5, true));
        }
    }
}
