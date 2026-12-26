/* Copyright (c) 2026 bhgv
 * EN: Use a native bitmap fill record with a live image and copied matrix.
 * RU: Использовать запись bitmap-заливки с живым изображением и копией матрицы.
 */
package
{
    import flash.display.BitmapData;
    import flash.display.GraphicsBitmapFill;
    import flash.display.GraphicsPath;
    import flash.display.GraphicsEndFill;
    import flash.display.IGraphicsData;
    import flash.display.MovieClip;
    import flash.display.Shape;
    import flash.geom.Matrix;

    public class GraphicsBitmapFillTutorial extends MovieClip
    {
        public function GraphicsBitmapFillTutorial()
        {
            super();
            var tex:BitmapData = new BitmapData(2, 2, false, 0x224466);
            var matrix:Matrix = new Matrix(20, 0, 0, 20, 0, 0);
            var fill:GraphicsBitmapFill = new GraphicsBitmapFill(tex, matrix, false);
            var path:GraphicsPath = new GraphicsPath();
            path.moveTo(0, 0);
            path.lineTo(40, 0);
            path.lineTo(40, 40);
            path.lineTo(0, 40);
            path.lineTo(0, 0);
            var records:Vector.<IGraphicsData> = new Vector.<IGraphicsData>();
            records.push(fill, path, new GraphicsEndFill());

            // EN: Publish the paint and path together; subsequently update a pixel.
            // RU: Опубликовать заливку и путь вместе; затем поменять пиксель.
            var shape:Shape = new Shape();
            addChild(shape);
            shape.graphics.drawGraphicsData(records);
            matrix.a = 100;
            tex.setPixel(1, 1, 0xff0000);
            trace("live", fill.matrix === matrix, fill.bitmapData.getPixel(1, 1));
            trace("coverage", shape.hitTestPoint(35, 35, true),
                shape.hitTestPoint(45, 45, true));
        }
    }
}
