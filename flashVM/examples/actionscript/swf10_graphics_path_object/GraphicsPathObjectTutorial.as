/* Copyright (c) 2026 bhgv
 * EN: Edit one live path from two native objects, then draw it.
 * RU: Редактировать один живой путь из двух нативных объектов и нарисовать.
 */
package
{
    import flash.display.GraphicsPath;
    import flash.display.MovieClip;
    import flash.display.Shape;

    public class GraphicsPathObjectTutorial extends MovieClip
    {
        public function GraphicsPathObjectTutorial()
        {
            super();

            // EN: The first method creates missing typed vectors.
            // RU: Первый метод создаёт отсутствующие типизированные векторы.
            var path:GraphicsPath = new GraphicsPath();
            path.moveTo(0, 0);
            path.lineTo(30, 0);

            // EN: Another object retains the same vectors (not a snapshot).
            // RU: Другой объект удерживает те же векторы (не снимок).
            var editor:GraphicsPath = new GraphicsPath(path.commands, path.data);
            editor.lineTo(0, 30);
            editor.lineTo(0, 0);
            trace("commands", path.commands.length, editor.commands === path.commands);

            // EN: Drawing consumes a snapshot via the ordinary Graphics API.
            // RU: Рисование потребляет снимок обычным API Graphics.
            var shape:Shape = new Shape();
            addChild(shape);
            shape.graphics.beginFill(0x224466);
            shape.graphics.drawPath(path.commands, path.data, path.winding);
            shape.graphics.endFill();
            trace("hit", shape.hitTestPoint(5, 5, true), shape.hitTestPoint(25, 25, true));
        }
    }
}
