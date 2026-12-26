/* Copyright (c) 2026 bhgv
 * EN: Draw two ordered fills using a single typed graphics-data batch.
 * RU: Нарисовать две заливки одним типизированным графическим пакетом.
 */
package
{
    import flash.display.GraphicsPath;
    import flash.display.GraphicsTrianglePath;
    import flash.display.GraphicsSolidFill;
    import flash.display.GraphicsEndFill;
    import flash.display.IGraphicsData;
    import flash.display.MovieClip;
    import flash.display.Shape;

    public class DrawGraphicsDataTutorial extends MovieClip
    {
        public function DrawGraphicsDataTutorial()
        {
            super();
            var path:GraphicsPath = new GraphicsPath();
            path.moveTo(0, 0);
            path.lineTo(30, 0);
            path.lineTo(0, 30);
            path.lineTo(0, 0);
            var mesh:GraphicsTrianglePath = new GraphicsTrianglePath(
                Vector.<Number>([40, 0, 70, 0, 40, 30]));

            // EN: The batch preserves order and copies geometry at draw time.
            // RU: Пакет сохраняет порядок и копирует геометрию в момент рисования.
            var records:Vector.<IGraphicsData> = new Vector.<IGraphicsData>();
            records.push(new GraphicsSolidFill(0x224466), path,
                new GraphicsSolidFill(0xaa6633), mesh, new GraphicsEndFill());
            var shape:Shape = new Shape();
            addChild(shape);
            shape.graphics.drawGraphicsData(records);
            trace("coverage", shape.hitTestPoint(5, 5, true),
                shape.hitTestPoint(45, 5, true), shape.hitTestPoint(65, 25, true));
        }
    }
}
