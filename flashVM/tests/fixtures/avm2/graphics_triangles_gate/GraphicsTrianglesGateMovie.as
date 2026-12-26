/* Copyright (c) 2026 bhgv
 * EN: Ensure the SWF9 method table does not expose drawTriangles.
 * RU: Убедиться, что таблица SWF9 не открывает drawTriangles.
 */
package
{
    import flash.display.MovieClip;

    public class GraphicsTrianglesGateMovie extends MovieClip
    {
        public function GraphicsTrianglesGateMovie()
        {
            super();
            var pen:Object = graphics;
            trace("triangles gate", "drawTriangles" in pen, pen.hasOwnProperty("drawTriangles"));
        }
    }
}
