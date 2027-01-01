/* Copyright (c) 2026 bhgv
 * EN: Draw one tilted bitmap patch using local UV and Matrix3D.
 * RU: Нарисовать наклонённый участок bitmap с локальными UV и Matrix3D.
 */
package
{
    import flash.display.MovieClip;
    import flash.display.BitmapData;
    import flash.geom.Matrix3D;
    import flash.geom.PerspectiveProjection;
    import flash.geom.Point;

    public class GraphicsProjectiveMeshTutorial extends MovieClip
    {
        public function GraphicsProjectiveMeshTutorial()
        {
            super();
            // EN: Four different texture quadrants. / RU: Четыре разных квадранта текстуры.
            var texture:BitmapData = new BitmapData(2, 2, false, 0xff0000);
            texture.setPixel(1, 0, 0x00ff00);
            texture.setPixel(0, 1, 0x0000ff);
            texture.setPixel(1, 1, 0xffee00);

            var patch:MovieClip = new MovieClip();
            this.addChild(patch);
            patch.transform.perspectiveProjection = new PerspectiveProjection();
            var camera:PerspectiveProjection = patch.transform.perspectiveProjection;
            camera.focalLength = 250;
            camera.projectionCenter = new Point(0, 0);
            // EN: Depth rises with local x; the patch narrows with distance.
            // RU: Глубина растёт с локальным x; участок сужается вдаль.
            patch.transform.matrix3D = new Matrix3D(Vector.<Number>([
                1.3, 0.2, 2.5, 0,
                0, 1, 0, 0,
                0, 0, 1, 0,
                30, 20, 0, 1
            ]));
            patch.graphics.beginBitmapFill(texture, null, false, false);
            patch.graphics.drawTriangles(Vector.<Number>([0, 0, 80, 0, 0, 80, 80, 80]),
                Vector.<int>([0, 1, 2, 1, 3, 2]),
                Vector.<Number>([0, 0, 1, 0, 0, 1, 1, 1]));
            patch.graphics.endFill();
            trace("tilted texture ready");
        }
    }
}
