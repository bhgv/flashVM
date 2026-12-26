/* Copyright (c) 2026 bhgv
 * EN: Both cubic entry points on SWF 13.
 * RU: Обе точки входа кубических кривых на SWF 13.
 */
package
{
    import flash.display.MovieClip;
    import flash.display.Shape;

    public class GraphicsPathCubicMovie extends MovieClip
    {
        public function GraphicsPathCubicMovie()
        {
            super();
            var a:Shape = new Shape();
            var b:Shape = new Shape();
            addChild(a);
            addChild(b);
            b.x = 100;
            var pen:Object = a.graphics;
            trace("cubic reflection", "cubicCurveTo" in pen, pen.hasOwnProperty("cubicCurveTo"),
                pen.propertyIsEnumerable("cubicCurveTo"));
            // EN: The same closed cubic via both entry points.
            // RU: Одна замкнутая кубическая кривая через обе точки входа.
            a.graphics.beginFill(0x224466);
            a.graphics.drawPath(Vector.<int>([1, 6, 2]),
                Vector.<Number>([0, 0, 0, 80, 80, 80, 80, 0, 0, 0]));
            b.graphics.beginFill(0x224466);
            b.graphics.moveTo(0, 0);
            b.graphics.cubicCurveTo(0, 80, 80, 80, 80, 0);
            b.graphics.lineTo(0, 0);
            trace("cubic", a.hitTestPoint(40, 40, true), a.hitTestPoint(40, 70, true),
                b.hitTestPoint(140, 40, true), b.hitTestPoint(140, 70, true));
        }
    }
}
