/* Copyright (c) 2026 bhgv
 * EN: Create one editable stroke record; publish a snapshot twice.
 * RU: Создать редактируемую запись обводки; дважды опубликовать копию.
 */
package
{
    import flash.display.MovieClip;
    import flash.display.GraphicsPath;
    import flash.display.GraphicsSolidFill;
    import flash.display.GraphicsStroke;
    import flash.display.IGraphicsData;
    import flash.display.IGraphicsStroke;

    public class GraphicsStrokeTutorial extends MovieClip
    {
        public function GraphicsStrokeTutorial()
        {
            super();
            // EN: A solid fill describes the paint inside the line, not the shape.
            // RU: SolidFill описывает цвет внутри линии, а не заливку фигуры.
            var paint:GraphicsSolidFill = new GraphicsSolidFill(0xcc6600, 1);
            // EN: Width in pixels, normal scaling, square caps, bevel joints.
            // RU: Толщина в пикселях, обычный масштаб, квадратные торцы, фаски.
            var stroke:GraphicsStroke = new GraphicsStroke(8, false, "normal",
                "square", "bevel", 3, paint);
            var path:GraphicsPath = new GraphicsPath();
            path.moveTo(20, 20);
            path.lineTo(100, 20);
            path.lineTo(100, 50);
            var batch:Vector.<IGraphicsData> = new Vector.<IGraphicsData>();
            batch.push(stroke, path);
            graphics.drawGraphicsData(batch);
            trace("first", stroke is IGraphicsStroke, stroke.fill === paint, stroke.thickness);

            // EN: Edit the source. Existing paths keep the orange 8-pixel stroke.
            // RU: Изменяем источник. Старые пути сохраняют оранжевую линию в 8 px.
            paint.color = 0x2266cc;
            stroke.thickness = 4;
            path.commands.length = 0;
            path.data.length = 0;
            path.moveTo(20, 80);
            path.lineTo(100, 80);
            graphics.drawGraphicsData(batch);
            trace("second", stroke.thickness, paint.color);

            // EN: No fill means no stroke on subsequent paths.
            // RU: Без fill последующие пути не имеют обводки.
            stroke.fill = null;
            path.commands.length = 0;
            path.data.length = 0;
            path.moveTo(20, 100);
            path.lineTo(100, 100);
            graphics.drawGraphicsData(batch);
            trace("disabled", stroke.fill === null);
        }
    }
}
