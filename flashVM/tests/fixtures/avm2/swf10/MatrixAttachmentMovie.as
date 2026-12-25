// Copyright (c) 2026 bhgv
// EN: Every mutator acts on the exact Matrix3D bound to one clip.
// RU: Каждый метод изменения работает с той же Matrix3D, привязанной к одному клипу.
package
{
    import flash.display.MovieClip;
    import flash.geom.Matrix3D;
    import flash.geom.Matrix;
    import flash.geom.Vector3D;

    public class MatrixAttachmentMovie extends MovieClip
    {
        public function MatrixAttachmentMovie()
        {
            super();
            var a:MovieClip = new MovieClip();
            var b:MovieClip = new MovieClip();
            addChild(a);
            addChild(b);
            var m:Matrix3D = new Matrix3D();
            a.transform.matrix3D = m;
            a.transform.matrix3D = m;
            trace("same", a.transform.matrix3D === m);
            try
            {
                b.transform.matrix3D = m;
            }
            catch (e:ArgumentError)
            {
                trace("owner", e.errorID, String(e));
            }
            trace("other", b.transform.matrix3D == null);

            // EN: Position and rawData reads are copies; writes publish through the live matrix.
            // RU: Чтение position и rawData даёт копии; запись публикует живую матрицу.
            m.position = new Vector3D(10, 20, 30);
            var v:Vector.<Number> = m.rawData;
            v[12] = 50;
            trace("copy", a.x, a.y, m.position.z);
            m.rawData = v;
            trace("raw", a.x, a.y, m.position.z);
            var dynamicMatrix:Object = m;
            var method:String = "appendTranslation";
            dynamicMatrix[method](2, 3, 4);
            m.prependTranslation(1, 2, 3);
            trace("translate", a.x, a.y, m.position.z);
            m.appendScale(2, 2, 2);
            m.prependScale(0.5, 0.5, 0.5);
            trace("scale", a.x, a.y, m.position.z);
            var independent:Matrix3D = m.clone();
            independent.identity();
            trace("clone", a.x, independent.position.x);
            var relative:Matrix3D = a.transform.getRelativeMatrix3D(this);
            relative.identity();
            trace("relative", a.x, relative.position.x);

            // EN: Check each transactional mutation and the finite attachment boundary.
            // RU: Проверить транзакционные изменения и границу конечных коэффициентов.
            m.identity();
            m.appendTranslation(10, 20, 30);
            trace("inverse", m.invert(), a.x, a.y, m.position.z);
            m.transpose();
            trace("transpose", a.x, a.y, m.position.z);
            m.identity();
            m.appendRotation(90, Vector3D.Z_AXIS);
            trace("rotation", Math.round(m.rawData[1]), a.x, a.y);
            m.identity();
            var target:Matrix3D = new Matrix3D();
            target.appendTranslation(20, 40, 60);
            m.interpolateTo(target, 0.5);
            trace("interpolate", a.x, a.y, m.position.z);
            trace("recompose", m.recompose(target.decompose()), a.x, a.y, m.position.z);
            v = m.rawData;
            v[12] = Number.POSITIVE_INFINITY;
            try
            {
                m.rawData = v;
            }
            catch (e:ArgumentError)
            {
                trace("invalid", e.errorID);
            }
            trace("retained", a.x, a.y, m.position.z, a.transform.matrix3D === m);

            // EN: Coercion can run guest code before publication. Read the resulting matrix.
            // RU: Приведение может выполнить гостевой код до записи. Учесть итоговую матрицу.
            m.identity();
            var step:Matrix3D = new Matrix3D();
            step.appendTranslation(10, 20, 30);
            m.append(step);
            m.prepend(step);
            trace("compose", a.x, a.y, m.position.z);
            var coercible:Object = {
                valueOf: function():Number
                {
                    m.appendTranslation(3, 0, 0);
                    return 2;
                }
            };
            dynamicMatrix[method](coercible, 0, 0);
            trace("callback", a.x, a.y, m.position.z);
            m.position = new Vector3D(20, 40, 60);

            // EN: Detach on replace; one matrix may subsequently belong to a different clip.
            // RU: Отвязать при замене; затем матрица может принадлежать другому клипу.
            a.transform.matrix3D = independent;
            b.transform.matrix3D = m;
            m.appendTranslation(3, 4, 5);
            trace("reused", a.x, b.x, b.y, m.position.z);
            b.transform.matrix = new Matrix(1, 0, 0, 1, 7, 8);
            m.identity();
            trace("detached", b.x, b.y, b.transform.matrix3D == null);
            a.transform.matrix3D = null;
            trace("clear", a.x, a.y, a.transform.matrix3D == null);
        }
    }
}
