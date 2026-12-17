// Copyright (c) 2026 bhgv
// EN: Check Player 9 geometry mutators, clipping boundaries and numeric edge cases.
// RU: Проверить изменения геометрии, границы обрезки и особые числа Player 9.
package demo
{
    import flash.display.Sprite;
    import flash.geom.ColorTransform;
    import flash.geom.Matrix;
    import flash.geom.Point;
    import flash.geom.Rectangle;


    public final class GeometryEdgesMovie extends Sprite
    {
        // EN: Replay geometry values through ordinary SWF 9 playback.
        // RU: Проверить геометрические значения обычным воспроизведением SWF 9.
        public function GeometryEdgesMovie()
        {
            points();
            rectangles();
            matrices();
            trace("color", new ColorTransform(1, 2, 3, 4, 5, 6, 7, 8).toString());
        }


        // EN: Check copy identity, arithmetic and normalization of typed Points.
        // RU: Проверить независимость копии, арифметику и нормировку типизированных Point.
        private function points():void
        {
            var p:Point = new Point(3, 4);
            var copy:Point = p.clone();
            var sum:Point = p.add(new Point(2, 3));
            var difference:Point = p.subtract(new Point(2, 3));
            trace("point", p.length, p.equals(copy), p !== copy, sum.x, sum.y, difference.x, difference.y);
            copy.offset(1, -3);
            p.normalize(10);
            trace("normalized", p.x, p.y, p.length, copy.x, copy.y);
            var zero:Point = new Point();
            zero.normalize(5);
            var invalid:Point = new Point(NaN, 4);
            invalid.normalize(5);
            trace("normalize edges", zero.x, zero.y, isNaN(invalid.x), invalid.y);
            try
            {
                p.equals(null);
            }
            catch (err:TypeError)
            {
                trace("point null", err.errorID);
            }
        }


        // EN: Trace snapshots after side and corner writes and test contact without overlap.
        // RU: Вывести снимки после изменения сторон и проверить касание без пересечения.
        private function rectangles():void
        {
            var r:Rectangle = new Rectangle(2, 3, 8, 6);
            var copy:Rectangle = r.clone();
            trace("rect", r.equals(copy), r !== copy, r.left, r.top, r.right, r.bottom);
            trace("contains", r.contains(2, 3), r.contains(10, 3), r.contains(2, 9), r.contains(NaN, 3));
            var touching:Rectangle = new Rectangle(10, 3, 2, 2);
            var overlap:Rectangle = new Rectangle(8, 7, 4, 4);
            trace("overlap", r.intersects(touching), r.intersects(overlap),
                r.intersection(touching), r.intersection(overlap), r.union(overlap));
            r.left = 1;
            r.top = 2;
            r.right = 9;
            r.bottom = 7;
            var corner:Point = r.bottomRight;
            var size:Point = r.size;
            trace("sides", r.topLeft, corner, size);
            r.topLeft = new Point(2, 4);
            r.bottomRight = new Point(12, 14);
            r.size = new Point(7, 5);
            r.inflate(1, 2);
            r.offset(3, -1);
            trace("mutated", r, "snapshot", corner, size);
            copy.setEmpty();
            trace("empty", copy.isEmpty(), copy, copy.union(r));
            trace("short circuit", copy.intersection(null), copy.intersects(null));

            var unordered:Rectangle = new Rectangle(2, 3, NaN, 8);
            var cropped:Rectangle = unordered.intersection(r);
            var merged:Rectangle = unordered.union(r);
            trace("unordered", unordered.isEmpty(), unordered.intersects(r), isNaN(cropped.width),
                isNaN(merged.width), unordered.contains(4, 5));
        }


        // EN: Verify affine operation order under nonuniform scaling and exact singular cases.
        // RU: Проверить порядок операций при неравномерном масштабе и вырожденных матрицах.
        private function matrices():void
        {
            var m:Matrix = new Matrix(2, 1, -1, 3, 4, 5);
            m.concat(new Matrix(1, 2, 3, 4, 5, 6));
            trace("concat", m.a, m.b, m.c, m.d, m.tx, m.ty);
            m.identity();
            m.translate(3, 5);
            m.scale(2, 4);
            m.rotate(Math.PI / 2);
            trace("compose", rounded(m.a), rounded(m.b), rounded(m.c), rounded(m.d),
                rounded(m.tx), rounded(m.ty));
            m.createBox(2, 3, Math.PI / 2, 11, 13);
            trace("box", rounded(m.a), rounded(m.b), rounded(m.c), rounded(m.d), m.tx, m.ty);
            m.createGradientBox(1638.4, 3276.8, Math.PI / 2, -819.2, -1638.4);
            trace("gradient", rounded(m.a), rounded(m.b), rounded(m.c), rounded(m.d), m.tx, m.ty);
            m = new Matrix(Number.POSITIVE_INFINITY, 0, 0, 2, 0, 5);
            m.concat(new Matrix(2, 0, 0, 3));
            trace("axis infinity", m.a, m.b, m.c, m.d, m.tx, m.ty);
            m = new Matrix(1, 2, 2, 4, 5, 7);
            m.invert();
            trace("singular", m.a, m.d, m.tx, m.ty);
            m = new Matrix(0, 0, 0, 2, 5, 8);
            m.invert();
            trace("zero scale", m.a, m.d, m.tx, m.ty);
        }


        // EN: Remove floating-point variation when printing right-angle rotations.
        // RU: Удалить погрешность при выводе поворотов на прямой угол.
        private function rounded(value:Number):int
        {
            return int(Math.round(value));
        }
    }
}
