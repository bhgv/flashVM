// Copyright (c) 2026 bhgv
// EN: A SWF 9 caller must not see the SWF 10 Transform members.
// RU: Вызывающий код SWF 9 не должен видеть члены Transform SWF 10.
package
{
    import flash.display.MovieClip;
    import flash.display.Shape;


    // EN: Use only dynamically spelled names to avoid accidental SWF 10 type imports.
    // RU: Использовать динамические имена без импорта типов SWF 10.
    public class SpatialGateMovie extends MovieClip
    {


        // EN: Observe reflection and read/write errors on the historical profile.
        // RU: Проверить рефлексию и ошибки чтения/записи в прежнем профиле.
        public function SpatialGateMovie()
        {
            super();
            // EN: A legacy Shape must not acquire the new fixed z property.
            // RU: Старый Shape не должен приобретать новое фиксированное свойство z.
            var shape:Shape = new Shape();
            var legacy:Object = shape;
            var zname:String = "z";
            trace("z gate", zname in legacy, legacy.hasOwnProperty(zname));
            var newer:Array = ["scaleZ", "rotationX", "rotationY", "rotationZ"];
            for each (var property:String in newer)
            {
                trace(property, property in legacy, legacy.hasOwnProperty(property));
            }
            // EN: The new spatial coordinate methods must also be absent in SWF 9.
            // RU: Новые пространственные методы также отсутствуют в SWF 9.
            trace("point gate", "local3DToGlobal" in legacy, "globalToLocal3D" in legacy,
                legacy.hasOwnProperty("local3DToGlobal"), legacy.hasOwnProperty("globalToLocal3D"));
            shape.x = 4.5;
            shape.y = 7;
            trace("affine", shape.x, shape.y, shape.transform.matrix.tx);
            var t:Object = transform;
            var key:String = "matrix3D";
            var method:String = "getRelativeMatrix3D";
            trace("members", key in t, method in t, "matrix" in t);
            trace("camera gate", "perspectiveProjection" in t, t.hasOwnProperty("perspectiveProjection"));
            trace("reflection", t.hasOwnProperty(key), t.hasOwnProperty(method), t.hasOwnProperty("matrix"));
            try
            {
                trace(t[key]);
            }
            catch (e:ReferenceError)
            {
                trace("read", e.errorID);
            }
            try
            {
                t[key] = null;
            }
            catch (e:ReferenceError)
            {
                trace("write", e.errorID);
            }
            try
            {
                t[method](this);
            }
            catch (e:ReferenceError)
            {
                trace("call", e.errorID);
            }
            try
            {
                t.matrix = null;
            }
            catch (e:TypeError)
            {
                trace("legacy null", e.errorID);
            }
        }
    }
}
