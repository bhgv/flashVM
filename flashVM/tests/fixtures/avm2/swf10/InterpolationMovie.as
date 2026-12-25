// Copyright (c) 2026 bhgv
// EN: Compare static and in-place Matrix3D interpolation at six decimal places.
// RU: Сравнить статическую интерполяцию Matrix3D и изменение на месте с шестью знаками.
package
{
    import flash.display.MovieClip;
    import flash.geom.Matrix3D;
    import flash.geom.Vector3D;


    // EN: Exercise raw rotation extraction, including a scaled basis.
    // RU: Проверить получение поворота, в том числе из масштабированного базиса.
    public class InterpolationMovie extends MovieClip
    {


        // EN: Check both endpoints, a quarter step and two angular midpoints.
        // RU: Проверить обе границы, четверть пути и две середины поворота.
        public function InterpolationMovie()
        {
            super();
            var a:Matrix3D = new Matrix3D();
            var b:Matrix3D = new Matrix3D();
            b.appendTranslation(10, 20, 30);
            trace("start", Matrix3D.interpolate(a, b, 0).position);
            trace("middle", Matrix3D.interpolate(a, b, 0.5).position);
            trace("end", Matrix3D.interpolate(a, b, 1).position);
            a.interpolateTo(b, 0.25);
            trace("in place", a.position, b.position);
            a.identity();
            b.identity();
            b.appendRotation(90, Vector3D.Z_AXIS);
            trace("rotation", basis(Matrix3D.interpolate(a, b, 0.5)));
            a.appendScale(2, 2, 2);
            b.appendScale(4, 4, 4);
            trace("scaled", basis(Matrix3D.interpolate(a, b, 0.5)));
            a.interpolateTo(a, 0.5);
            trace("self", basis(a));
        }


        // EN: Round the transformed unit X vector to isolate numeric noise.
        // RU: Округлить образ единичного вектора X для исключения погрешностей.
        private function basis(matrix:Matrix3D):String
        {
            var axis:Vector3D = matrix.transformVector(Vector3D.X_AXIS);
            return Math.round(axis.x * 1000000) / 1000000 + "," + Math.round(axis.y * 1000000) / 1000000;
        }
    }
}
