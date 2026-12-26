/* Copyright (c) 2026 bhgv
 * EN: Check eight live fields, retained gradient snapshots and batch rollback.
 * RU: Проверить восемь живых полей, копии градиента и откат пакета.
 */
package
{
    import flash.display.MovieClip;
    import flash.display.Shape;
    import flash.display.GraphicsGradientFill;
    import flash.display.GraphicsTrianglePath;
    import flash.display.GraphicsPath;
    import flash.display.GraphicsEndFill;
    import flash.display.GraphicsSolidFill;
    import flash.display.IGraphicsData;
    import flash.display.IGraphicsFill;
    import flash.geom.Matrix;

    public class GraphicsGradientDataMovie extends MovieClip
    {
        public function GraphicsGradientDataMovie()
        {
            super();
            graphics.beginFill(0x112233);
            graphics.drawRect(0, 0, 320, 240);
            graphics.endFill();

            var empty:GraphicsGradientFill = new GraphicsGradientFill();
            trace("defaults", empty.type, empty.colors === null, empty.alphas === null,
                empty.ratios === null, empty.matrix === null, empty.spreadMethod,
                empty.interpolationMethod, empty.focalPointRatio);
            trace("markers", empty is IGraphicsData, empty is IGraphicsFill,
                empty.constructor === GraphicsGradientFill);

            var colors:Array = [0xff0000, 0xff0000, 0x0000ff, 0x0000ff];
            var alphas:Array = [1, 1, 1, 1];
            var ratios:Array = [0, 127, 127, 255];
            var matrix:Matrix = new Matrix();
            matrix.createGradientBox(80, 40);
            var fill:GraphicsGradientFill = new GraphicsGradientFill("linear", colors, alphas,
                ratios, matrix, "pad", "rgb", 0);
            var typed:Vector.<IGraphicsFill> = new Vector.<IGraphicsFill>();
            typed.push(fill);
            trace("identity", fill.colors === colors, fill.alphas === alphas,
                fill.ratios === ratios, fill.matrix === matrix, typed[0] === fill);

            var a:Shape = new Shape();
            var b:Shape = new Shape();
            var c:Shape = new Shape();
            addChild(a);
            addChild(b);
            addChild(c);
            a.x = 10;
            a.y = 10;
            b.x = 110;
            b.y = 10;
            c.x = 210;
            c.y = 10;
            var path:GraphicsPath = new GraphicsPath();
            path.moveTo(0, 0);
            path.lineTo(80, 0);
            path.lineTo(80, 40);
            path.lineTo(0, 40);
            path.lineTo(0, 0);
            var list:Vector.<IGraphicsData> = new Vector.<IGraphicsData>();
            list.push(fill, path, new GraphicsEndFill());
            a.graphics.drawGraphicsData(list);
            // EN: The original pen uses the same selector/stop encoder.
            // RU: Обычное перо использует общий кодер селекторов и точек.
            b.graphics.beginGradientFill("linear", colors, alphas, ratios, matrix);
            b.graphics.drawRect(0, 0, 80, 40);
            b.graphics.endFill();

            // EN: Future batches observe live edits, previous paint does not.
            // RU: Последующие пакеты видят изменения; прежние стили — нет.
            colors[0] = colors[1] = 0x00ff00;
            colors[2] = colors[3] = 0xeeee00;
            matrix.tx = 20;
            c.graphics.drawGraphicsData(list);
            trace("edits", fill.colors[0], fill.matrix.tx, fill.constructor === GraphicsGradientFill);

            var radial:Shape = new Shape();
            addChild(radial);
            radial.x = 30;
            radial.y = 90;
            var radialMatrix:Matrix = new Matrix();
            radialMatrix.createGradientBox(80, 80);
            fill.type = "radial";
            fill.colors = [0xff8000];
            fill.alphas = [1];
            fill.ratios = [0];
            fill.matrix = radialMatrix;
            fill.spreadMethod = "reflect";
            fill.interpolationMethod = "linearRGB";
            fill.focalPointRatio = 0.25;
            trace("changed", fill.type, fill.spreadMethod, fill.interpolationMethod,
                fill.focalPointRatio, fill.constructor === GraphicsGradientFill);
            list.length = 0;
            list.push(fill, new GraphicsTrianglePath(Vector.<Number>([0, 0, 80, 0, 0, 80])),
                new GraphicsEndFill());
            radial.graphics.drawGraphicsData(list);
            trace("coverage", a.hitTestPoint(15, 15, true), c.hitTestPoint(235, 15, true),
                radial.hitTestPoint(45, 105, true), radial.hitTestPoint(100, 160, true));

            // EN: Invalid late records must not retain the preceding mesh.
            // RU: Неверная поздняя запись не должна сохранять предшествующий mesh.
            list.length = 0;
            list.push(new GraphicsSolidFill(0xffffff),
                new GraphicsTrianglePath(Vector.<Number>([0, 60, 40, 60, 0, 100])), empty);
            try
            {
                c.graphics.drawGraphicsData(list);
            }
            catch (e:ArgumentError)
            {
                trace("empty", e.errorID);
            }
            empty.colors = [0xffffff, 0xffffff];
            empty.alphas = [1, 1];
            empty.ratios = [255, 0];
            try
            {
                c.graphics.drawGraphicsData(list);
            }
            catch (e:ArgumentError)
            {
                trace("descending", e.errorID);
            }
            empty.ratios = new Array(2);
            try
            {
                c.graphics.drawGraphicsData(list);
            }
            catch (e:ArgumentError)
            {
                trace("sparse", e.errorID);
            }
            try
            {
                fill.spreadMethod = "invalid";
            }
            catch (e:ArgumentError)
            {
                trace("selector", e.errorID, fill.spreadMethod);
            }
            trace("rollback", c.hitTestPoint(215, 75, true));
        }
    }
}
