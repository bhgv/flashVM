/* Copyright (c) 2026 bhgv
 * EN: Exercise retained GraphicsPath field identity, methods and native drawPath.
 * RU: Проверить идентичность полей GraphicsPath, методы и нативный drawPath.
 */
package
{
    import flash.display.GraphicsPath;
    import flash.display.MovieClip;
    import flash.display.Shape;
    import flash.utils.getDefinitionByName;
    import flash.utils.getQualifiedClassName;

    public class GraphicsPathObjectMovie extends MovieClip
    {
        public function GraphicsPathObjectMovie()
        {
            super();
            var path:GraphicsPath = new GraphicsPath();
            trace("lazy", path.commands === null, path.data === null, path.winding);
            path.moveTo(0, 0);
            path.lineTo(40, 0);
            path.wideLineTo(0, 40);
            path.curveTo(0, 20, 0, 0);
            trace("commands", path.commands.join(","));
            trace("data", path.data.join(","));
            trace("type", path is GraphicsPath, getQualifiedClassName(path),
                path.constructor === getDefinitionByName("flash.display.GraphicsPath"));

            // EN: Original vectors are live, not copied by the native object.
            // RU: Исходные векторы живые, объект не создаёт их копий.
            var commands:Vector.<int> = path.commands;
            var data:Vector.<Number> = path.data;
            var second:GraphicsPath = new GraphicsPath(commands, data, "nonZero");
            trace("identity", second.commands === commands, second.data === data, second.winding);
            second.wideMoveTo(75, 75);
            trace("shared", commands.length, data.length, commands[4], data[14], data[15]);
            second.winding = "evenOdd";
            try
            {
                second.winding = "invalid";
            }
            catch (e:ArgumentError)
            {
                trace("winding error", e.errorID);
            }
            trace("winding", second.winding);
            trace("reflection", second.hasOwnProperty("commands"), second.propertyIsEnumerable("commands"));

            data.fixed = true;
            try
            {
                second.lineTo(10, 10);
            }
            catch (fixedError:RangeError)
            {
                trace("fixed", fixedError.errorID);
            }
            trace("unchanged", commands.length, data.length);
            data.fixed = false;

            // EN: Replace one field and lazily create the other.
            // RU: Заменить одно поле, другое создать лениво.
            second.commands = new Vector.<int>();
            second.data = null;
            second.moveTo(5, 6);
            trace("replacement", second.commands.length, second.data.length,
                second.commands === commands, commands.length);

            var shape:Shape = new Shape();
            addChild(shape);
            shape.graphics.beginFill(0x224466);
            shape.graphics.drawPath(path.commands, path.data, path.winding);
            shape.graphics.endFill();
            trace("shape", shape.hitTestPoint(5, 5, true), shape.hitTestPoint(39, 39, true));
        }
    }
}
