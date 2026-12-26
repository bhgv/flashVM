/* Copyright (c) 2026 bhgv
 * EN: Actual Graphics.drawPath with two winding policies and malformed input.
 * RU: Реальный Graphics.drawPath с двумя правилами заливки и неверными входами.
 */
package
{
    import flash.display.MovieClip;
    import flash.display.Shape;

    public class GraphicsPathMovie extends MovieClip
    {
        public function GraphicsPathMovie()
        {
            super();
            // EN: Opaque backdrop for the pixel oracle.
            // RU: Непрозрачный фон для проверки пикселей.
            graphics.beginFill(0x112233);
            graphics.drawRect(0, 0, 320, 240);
            graphics.endFill();
            var a:Shape = new Shape();
            var b:Shape = new Shape();
            addChild(a);
            addChild(b);
            b.x = 120;

            // EN: Both contours have equal winding. / RU: Обход обоих контуров одинаков.
            var pen:Object = a.graphics;
            trace("path reflection", "drawPath" in pen, pen.hasOwnProperty("drawPath"),
                pen.propertyIsEnumerable("drawPath"), "cubicCurveTo" in pen);
            var commands:Vector.<int> = Vector.<int>([1, 2, 2, 2, 2, 1, 2, 2, 2, 2]);
            var coords:Vector.<Number> = Vector.<Number>([0, 0, 100, 0, 100, 100, 0, 100, 0, 0,
                25, 25, 75, 25, 75, 75, 25, 75, 25, 25]);
            a.graphics.beginFill(0x224466);
            a.graphics.drawPath(commands, coords);
            b.graphics.beginFill(0x224466);
            b.graphics.drawPath(commands, coords, "nonZero");
            trace("winding", a.hitTestPoint(10, 10, true), a.hitTestPoint(50, 50, true),
                b.hitTestPoint(130, 10, true), b.hitTestPoint(170, 50, true));

            // EN: A malformed tail must not publish the preceding valid commands.
            // RU: Неверный хвост не должен публиковать предшествующие корректные команды.
            try
            {
                a.graphics.drawPath(Vector.<int>([1, 2, 99]), Vector.<Number>([200, 200, 260, 260]));
            }
            catch (e:ArgumentError)
            {
                trace("bad command", e.errorID);
            }
            try
            {
                a.graphics.drawPath(Vector.<int>([1, 2]), Vector.<Number>([200, 200, 260]));
            }
            catch (shortData:ArgumentError)
            {
                trace("short data", shortData.errorID);
            }

            // EN: Wide commands ignore the first pair and NO_OP consumes no data.
            // RU: Wide игнорирует первую пару, NO_OP не потребляет данные.
            var c:Shape = new Shape();
            addChild(c);
            c.graphics.beginFill(0x775533);
            c.graphics.drawPath(Vector.<int>([0, 4, 5, 3, 2]),
                Vector.<Number>([999, 999, 220, 10, -999, -999, 260, 10,
                    260, 50, 220, 50, 220, 10]), "evenOdd");
            trace("wide", c.hitTestPoint(230, 20, true), c.hitTestPoint(999, 999, true));
            trace("preserved", a.hitTestPoint(50, 50, true), a.hitTestPoint(220, 220, true));
            try
            {
                c.graphics.drawPath(Vector.<int>([6]), Vector.<Number>([1, 2, 3, 4, 5, 6]));
            }
            catch (cubic:ArgumentError)
            {
                trace("cubic gated", cubic.errorID);
            }
        }
    }
}
