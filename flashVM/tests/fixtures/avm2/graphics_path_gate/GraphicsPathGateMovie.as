/* Copyright (c) 2026 bhgv
 * EN: Reflection on Graphics methods in a SWF9 container.
 * RU: Рефлексия методов Graphics в контейнере SWF9.
 */
package
{
    import flash.display.MovieClip;
    public class GraphicsPathGateMovie extends MovieClip
    {
        public function GraphicsPathGateMovie()
        {
            super();
            var pen:Object = graphics;
            trace("path gate", "drawPath" in pen, pen.hasOwnProperty("drawPath"));
            trace("cubic gate", "cubicCurveTo" in pen, pen.hasOwnProperty("cubicCurveTo"));
            trace("legacy", "drawRect" in pen, pen.hasOwnProperty("drawRect"),
                pen.propertyIsEnumerable("drawRect"));
        }
    }
}
