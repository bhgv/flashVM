// Copyright (c) 2026 bhgv
// EN: Paint the result of a clipped, nonidentity color matrix on a small stage.
// RU: Нарисовать результат цветовой матрицы с обрезкой на небольшой сцене.
package
{
    import flash.display.Bitmap;
    import flash.display.BitmapData;
    import flash.display.Sprite;
    import flash.filters.ColorMatrixFilter;
    import flash.geom.Point;
    import flash.geom.Rectangle;

    public class ColorMatrixPixels extends Sprite
    {
        // EN: Filter a two-color source with a rectangle partly outside the image.
        // RU: Отфильтровать двухцветный источник с прямоугольником, выходящим за границу.
        public function ColorMatrixPixels()
        {
            var source:BitmapData = new BitmapData(8, 6, false, 0x882820);
            source.fillRect(new Rectangle(4, 0, 4, 6), 0x1060a0);
            var target:BitmapData = new BitmapData(12, 10, true, 0xff102030);
            var matrix:ColorMatrixFilter = new ColorMatrixFilter([
                0, 0, 1, 0, 16,
                0, 4, 0, 0, 0,
                1, 0, 0, 0, -32,
                0, 0, 0, 1, 0
            ]);
            target.applyFilter(source, new Rectangle(-2, 1, 8, 5), new Point(1, 2), matrix);
            var painted:Bitmap = new Bitmap(target);
            painted.x = 4;
            painted.y = 5;
            addChild(painted);
        }
    }
}
