/* Copyright (c) 2026 bhgv
 * EN: A tilted linear ramp and a normal path bitmap fill, without UVT.
 * RU: Наклонный линейный градиент и обычная bitmap-заливка, без UVT.
 */
package
{
    import flash.display.MovieClip;
    import flash.display.BitmapData;
    import flash.geom.Matrix;
    import flash.geom.Matrix3D;
    import flash.geom.PerspectiveProjection;
    import flash.geom.Point;

    public class GraphicsProjectivePaintTutorial extends MovieClip
    {
        public function GraphicsProjectivePaintTutorial()
        {
            super();
            var patch:MovieClip = new MovieClip();
            addChild(patch);
            patch.transform.perspectiveProjection = new PerspectiveProjection();
            var camera:PerspectiveProjection = patch.transform.perspectiveProjection;
            camera.focalLength = 250;
            camera.projectionCenter = new Point(0, 0);
            patch.transform.matrix3D = new Matrix3D(Vector.<Number>([
                1.3,0.2,2.5,0, 0,1,0,0, 0,0,1,0, 30,20,0,1
            ]));

            // EN: Bitmap matrix maps texels to local pixels.
            // RU: Матрица bitmap переводит тексели в локальные пиксели.
            var texture:BitmapData = new BitmapData(2, 1, false, 0xff8800);
            texture.setPixel(1, 0, 0x2266cc);
            patch.graphics.beginBitmapFill(texture, new Matrix(40,0,0,40,0,0), false, false);
            patch.graphics.drawRect(0, 0, 80, 40);
            patch.graphics.endFill();

            // EN: The gradient's width is local, so it remains on the tilted plane.
            // RU: Ширина градиента локальна; он остаётся на наклонной плоскости.
            var box:Matrix = new Matrix();
            box.createGradientBox(80, 40, 0, 0, 50);
            patch.graphics.beginGradientFill("linear", [0xff8800,0x2266cc], [1,1], [0,255], box);
            patch.graphics.drawRect(0, 50, 80, 40);
            patch.graphics.endFill();
            trace("projective path paints ready");
        }
    }
}
