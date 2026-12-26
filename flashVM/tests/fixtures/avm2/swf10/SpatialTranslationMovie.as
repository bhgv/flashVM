// Copyright (c) 2026 bhgv
// EN: Translation is shared by the scalar properties and the live Matrix3D.
// RU: Скалярные свойства переноса и живая Matrix3D используют общее состояние.
package
{
    import flash.display.MovieClip;
    import flash.geom.Matrix;
    import flash.geom.Matrix3D;
    import flash.geom.Vector3D;
    import flash.errors.IllegalOperationError;

    public class SpatialTranslationMovie extends MovieClip
    {
        public function SpatialTranslationMovie()
        {
            super();
            var a:MovieClip = new MovieClip();
            addChild(a);
            a.x = 10;
            a.y = 20;
            trace("flat", a.x, a.y, a.z, a.transform.matrix3D == null);

            // EN: Even zero promotes a sheared affine without moving the clip.
            // RU: Даже ноль переводит affine со сдвигом осей в 3D без перемещения.
            a.transform.matrix = new Matrix(2, 1, 3, 4, 10, 20);
            a.z = 0;
            var m:Matrix3D = a.transform.matrix3D;
            trace("promoted", a.transform.matrix == null, m.rawData);

            // EN: Late-bound access and reflection use the same fixed property.
            // RU: Динамический доступ и рефлексия используют то же фиксированное свойство.
            var dyn:Object = a;
            var key:String = "z";
            trace("members", key in dyn, dyn.hasOwnProperty(key), dyn.propertyIsEnumerable(key));
            a.x = 1.25;
            dyn["y"] = -4.5;
            dyn[key] = 42;
            trace("same", a.transform.matrix3D === m, a.x, a.y, a.z, m.rawData);

            m.position = new Vector3D(30, 40, 50);
            trace("from matrix", a.x, a.y, a.z);
            var child:MovieClip = new MovieClip();
            a.addChild(child);
            child.x = 5;
            child.y = 7;
            var point:Vector3D = child.transform.getRelativeMatrix3D(this).position;
            trace("child", point.x, point.y, point.z);

            // EN: Coercion can replace the attachment; write to the current one.
            // RU: Преобразование может заменить привязку; записать в актуальную матрицу.
            var second:Matrix3D = new Matrix3D();
            second.appendTranslation(9, 8, 7);
            var obj:Object = {valueOf: function():Number
            {
                a.transform.matrix3D = second;
                return 75;
            }};
            dyn[key] = obj;
            trace("reentrant", a.transform.matrix3D === second, a.x, a.y, a.z, m.position.z);
            try
            {
                dyn[key] = {valueOf: function():Number { throw new Error("stop"); }};
            }
            catch (err:Error)
            {
                trace("coercion failed", a.z);
            }

            // EN: The current finite-only spatial policy is transactional.
            // RU: Текущая политика конечных пространственных значений транзакционна.
            try { a.z = Number.POSITIVE_INFINITY; }
            catch (invalidZ:ArgumentError) { trace("invalid z", invalidZ.errorID, a.z); }
            try { a.x = Number.NaN; }
            catch (invalidX:ArgumentError) { trace("invalid x", invalidX.errorID, a.x); }

            a.transform.matrix = new Matrix(1, 0, 0, 1, 11, 12);
            second.appendTranslation(100, 100, 100);
            trace("reset", a.z, a.x, a.y, a.transform.matrix3D == null);
            a.z = -50;
            trace("again", a.transform.matrix3D !== second, a.z);

            // EN: Stage has a readable z but rejects its assignment.
            // RU: z сцены доступен для чтения, но запись запрещена.
            trace("stage", stage.z, key in stage);
            try { stage.z = 0; }
            catch (stageError:IllegalOperationError) { trace("stage setter", stageError.errorID); }
        }
    }
}
