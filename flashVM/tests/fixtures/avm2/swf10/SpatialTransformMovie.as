// Copyright (c) 2026 bhgv
// EN: Check staged Transform.matrix3D, relative queries, sealed public access and live identity.
// RU: Проверить поэтапный Transform.matrix3D, относительные запросы, доступ и идентичность.
package
{
    import flash.display.MovieClip;
    import flash.geom.Matrix;
    import flash.geom.Matrix3D;
    import flash.geom.Transform;
    import flash.geom.Vector3D;


    // EN: Exercise real native clip parent relationships through ASC bytecode.
    // RU: Проверить реальные связи клипов через байткод ASC.
    public class SpatialTransformMovie extends MovieClip
    {


        // EN: Run typed, runtime-name and bound invocations and print each contract.
        // RU: Выполнить типизированные, динамические и связанные вызовы и вывести контракты.
        public function SpatialTransformMovie()
        {
            super();
            var parentClip:MovieClip = new MovieClip();
            var child:MovieClip = new MovieClip();
            addChild(parentClip);
            parentClip.addChild(child);
            parentClip.x = 10;
            parentClip.y = 20;
            child.x = 5;
            child.y = 7;

            var t:Transform = parentClip.transform;
            var ct:Transform = child.transform;
            var dynamicTransform:Object = t;
            trace("initial", t.matrix.tx, t.matrix.ty, t.matrix3D == null,
                  "matrix3D" in dynamicTransform, "getRelativeMatrix3D" in dynamicTransform);
            trace("reflection", dynamicTransform.hasOwnProperty("matrix3D"),
                  dynamicTransform.hasOwnProperty("getRelativeMatrix3D"),
                  dynamicTransform.propertyIsEnumerable("matrix3D"));
            trace("flat", ct.getRelativeMatrix3D(this) == null);
            var authored:Matrix3D = new Matrix3D();
            authored.appendTranslation(50, 20, 100);
            t.matrix3D = authored;
            authored.appendTranslation(30, 0, 0);
            var copy:Matrix3D = t.matrix3D;
            copy.appendTranslation(0, 30, 0);
            trace("attached", t.matrix3D.position, t.matrix == null, parentClip.x, parentClip.y,
                  copy === authored, t.matrix3D === authored);
            var key:String = "matrix3D";
            trace("late", dynamicTransform[key].position);
            trace("relative", ct.getRelativeMatrix3D(parentClip).position);
            trace("world", ct.getRelativeMatrix3D(this).position);
            var method:Function = ct.getRelativeMatrix3D;
            trace("bound", method(this).position, method.length);

            try
            {
                ct.getRelativeMatrix3D(null);
            }
            catch (e:TypeError)
            {
                trace("null target", e.errorID);
                trace("null text", String(e));
            }
            try
            {
                dynamicTransform[key] = new Matrix();
            }
            catch (e:TypeError)
            {
                trace("wrong matrix", e.errorID);
            }
            try
            {
                ct.getRelativeMatrix3D.apply(ct, []);
            }
            catch (e:ArgumentError)
            {
                trace("arity", e.errorID);
            }
            var invalid:Matrix3D = new Matrix3D();
            var invalidRaw:Vector.<Number> = invalid.rawData;
            invalidRaw[0] = Number.POSITIVE_INFINITY;
            invalid.rawData = invalidRaw;
            try
            {
                t.matrix3D = invalid;
            }
            catch (e:ArgumentError)
            {
                trace("nonfinite", e.errorID);
            }
            trace("retained", t.matrix3D.position);
            t.matrix = new Matrix(1, 0, 0, 1, 11, 12);
            trace("affine", t.matrix3D == null, t.matrix.tx, t.matrix.ty, ct.getRelativeMatrix3D(this) == null);
            dynamicTransform[key] = authored;
            var methodName:String = "getRelativeMatrix3D";
            trace("late call", dynamicTransform[methodName](this).position);
            t.matrix3D = null;
            trace("cleared", t.matrix3D == null, t.matrix.tx, t.matrix.ty);
            t.matrix = new Matrix(2, 3, 4, 5, 6, 7);
            t.matrix = null;
            trace("promoted", t.matrix == null, t.matrix3D.rawData);
            trace("description", "" + t.matrix3D, String(t.matrix3D));
            t.matrix = null;
            trace("promoted again", t.matrix3D.rawData);
            var moved:Matrix3D = new Matrix3D();
            moved.appendTranslation(10, 20, 30);
            t.matrix3D = moved;
            t.matrix = null;
            trace("preserved", t.matrix == null, t.matrix3D.position);
            t.matrix3D = null;
            trace("identity", t.matrix, t.matrix3D == null);
        }
    }
}
