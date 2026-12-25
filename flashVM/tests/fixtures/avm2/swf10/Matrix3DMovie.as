// Copyright (c) 2026 bhgv
// EN: Compile a signed, fractional matrix and its inverse with public AS3 calls.
// RU: Скомпилировать матрицу с дробными координатами разных знаков и её инверсию через AS3.
package
{
    import flash.display.MovieClip;
    import flash.geom.Matrix3D;
    import flash.geom.Vector3D;


    // EN: Test order, clone isolation, homogeneous output and inversion.
    // RU: Проверить порядок, независимость копии, однородный результат и обращение.
    public class Matrix3DMovie extends MovieClip
    {


        // EN: Transform two points in place and verify recovery with the inverse matrix.
        // RU: Преобразовать две точки на месте и восстановить их обратной матрицей.
        public function Matrix3DMovie()
        {
            super();
            var model:Matrix3D = new Matrix3D();
            model.appendScale(2, 4, -1);
            model.appendTranslation(-0.25, 1.5, 4);
            var input:Vector3D = new Vector3D(1.5, -0.25, 7);
            var p:Vector3D = model.transformVector(input);
            trace("point", p.x, p.y, p.z, p.w);
            trace("det", model.determinant);
            var d:Vector3D = model.deltaTransformVector(input);
            trace("delta", d.x, d.y, d.z);
            var vertices:Vector.<Number> = Vector.<Number>([1.5, -0.25, 7, 0, 0, 0]);
            model.transformVectors(vertices, vertices);
            trace("points", vertices.join("|"));
            var inverse:Matrix3D = model.clone();
            trace("invert", inverse.invert());
            inverse.transformVectors(vertices, vertices);
            trace("restored", vertices.join("|"));
            trace("position", model.position.x, model.position.y, model.position.z);
            var raw:Vector.<Number> = model.rawData;
            raw[0] = 0;
            trace("before", model.rawData[0]);
            model.rawData = raw;
            trace("singular", model.invert(), model.determinant);
        }
    }
}
