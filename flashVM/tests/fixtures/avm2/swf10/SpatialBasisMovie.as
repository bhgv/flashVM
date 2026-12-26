// Copyright (c) 2026 bhgv
// EN: End-to-end shared scene scalar contract in interpreter and JIT.
// RU: Сквозной контракт общих скаляров сцены в интерпретаторе и JIT.
package
{
    import flash.display.MovieClip;
    import flash.display.Shape;
    import flash.geom.Matrix3D;

    public class SpatialBasisMovie extends MovieClip
    {
        public function SpatialBasisMovie()
        {
            super();
            var shape:Shape = new Shape();
            addChild(shape);
            trace("defaults", shape.scaleZ, shape.rotationX, shape.rotationY, shape.rotationZ,
                  shape.transform.matrix3D == null);
            shape.rotationZ = 450;
            trace("flat alias", rounded(shape.rotation), rounded(shape.rotationZ), shape.transform.matrix3D == null);
            shape.rotation = 0;
            shape.scaleX = 2;
            shape.scaleY = 3;
            shape.x = 10;
            shape.y = 20;
            shape.scaleZ = 1;
            var live:Matrix3D = shape.transform.matrix3D;
            trace("promote", shape.scaleX, shape.scaleY, shape.scaleZ, live != null);
            shape.scaleX = -2;
            shape.scaleY = 0;
            shape.rotationX = 90;
            shape.scaleY = 4;
            shape.z = 30;
            trace("restore", shape.scaleX, shape.scaleY, shape.scaleZ, shape.rotationX,
                  shape.transform.matrix3D === live);
            var raw:Vector.<Number> = live.rawData;
            trace("columns", rounded(raw[0]), rounded(raw[4]), rounded(raw[5]), rounded(raw[6]),
                  rounded(raw[9]), rounded(raw[10]), raw[12], raw[13], raw[14]);
            shape.rotationY = 110;
            shape.rotationZ = -270;
            trace("angles", shape.rotationX, shape.rotationY, shape.rotationZ, shape.rotation);
            live.rawData = Vector.<Number>([2,0,0,0,3,4,0,0,0,0,-5,0,11,12,13,1]);
            trace("raw reset", shape.scaleX, shape.scaleY, shape.scaleZ, shape.rotationX,
                  shape.rotationY, shape.rotationZ);
            shape.scaleY = 10;
            shape.rotationZ = 90;
            raw = live.rawData;
            trace("shear", rounded(raw[0]), rounded(raw[1]), rounded(raw[4]), rounded(raw[5]),
                  raw[10], raw[12], raw[13], raw[14]);
            shape.scaleX = -4;
            live.position = new flash.geom.Vector3D(17, 18, 19);
            trace("position", shape.scaleX, shape.x, shape.y, shape.z);
            trace("fixed", "scaleZ" in shape, shape.hasOwnProperty("rotationX"),
                  shape.propertyIsEnumerable("rotationY"));
            try
            {
                shape.rotationX = Number.NaN;
            }
            catch (e:ArgumentError)
            {
                trace("invalid", e.errorID);
            }
            try
            {
                stage.scaleZ = 2;
            }
            catch (e:Error)
            {
                trace("stage scale", e.errorID);
            }
            try
            {
                stage.rotationY = 30;
            }
            catch (e:Error)
            {
                trace("stage angle", e.errorID);
            }
            shape.transform.matrix3D = null;
            trace("clear", shape.transform.matrix3D == null, shape.scaleZ, shape.rotationX);
            shape.rotationX = 0;
            trace("zero angle", shape.transform.matrix3D != null, shape.rotationX);
        }


        // EN: Avoid relying on the last binary32 trigonometric digits.
        // RU: Не зависеть от последних знаков тригонометрии binary32.
        private function rounded(value:Number):Number
        {
            return Math.round(value * 1000) / 1000;
        }
    }
}
