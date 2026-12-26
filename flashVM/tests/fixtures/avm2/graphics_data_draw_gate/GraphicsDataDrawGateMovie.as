/* Copyright (c) 2026 bhgv
 * EN: The SWF9 method table must not expose drawGraphicsData.
 * RU: Таблица методов SWF9 не должна открывать drawGraphicsData.
 */
package
{
    import flash.display.MovieClip;

    public class GraphicsDataDrawGateMovie extends MovieClip
    {
        public function GraphicsDataDrawGateMovie()
        {
            super();
            var pen:Object = graphics;
            trace("graphics data gate", "drawGraphicsData" in pen,
                pen.hasOwnProperty("drawGraphicsData"));
        }
    }
}
