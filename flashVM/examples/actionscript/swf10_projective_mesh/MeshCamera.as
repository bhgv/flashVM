/* Copyright (c) 2027 bhgv
 * EN: Project a masked patch and a weighted triangle, then clip against the eye.
 * RU: Спроецировать участок под маской и треугольник с весами, затем отсечь по камере.
 */
package
{
    import flash.display.BitmapData;
    import flash.display.GraphicsBitmapFill;
    import flash.display.GraphicsEndFill;
    import flash.display.GraphicsTrianglePath;
    import flash.display.IGraphicsData;
    import flash.display.MovieClip;
    import flash.geom.Matrix3D;
    import flash.geom.PerspectiveProjection;
    import flash.geom.Point;


    // EN: Compare local UV, local UVT and camera depth on one stage.
    // RU: Сравнить локальные UV, UVT и глубину камеры на одной сцене.
    public class MeshCamera extends MovieClip
    {
        // EN: Retain the geometry while keeping its texture live.
        // RU: Сохранить геометрию со ссылкой на изменяемую текстуру.
        public function MeshCamera()
        {
            super();
            this.graphics.beginFill(0x112233);
            this.graphics.drawRect(0, 0, 320, 240);
            this.graphics.endFill();
            var tile:BitmapData = new BitmapData(2, 2, false, 0xff0000);
            tile.setPixel(1, 0, 0x00ff00);
            tile.setPixel(0, 1, 0x0000ff);

            var patch:MovieClip = this.tilted(30, 20);
            var order:Object = Vector.<int>([0, 1, 2, 1, 3, 2]);
            var uv:Object = Vector.<Number>([0, 0, 1, 0, 0, 1, 1, 1]);
            var path:GraphicsTrianglePath = new GraphicsTrianglePath(
                Vector.<Number>([0, 0, 80, 0, 0, 80, 80, 80]), order, uv);
            patch.graphics.drawGraphicsData(Vector.<IGraphicsData>([
                new GraphicsBitmapFill(tile, null, false, false), path, new GraphicsEndFill()
            ]));
            uv[0] = 50;
            var aperture:MovieClip = new MovieClip();
            this.addChild(aperture);
            aperture.graphics.beginFill(0xffffff);
            aperture.graphics.drawRect(36, 24, 35, 67);
            aperture.graphics.endFill();
            patch.mask = aperture;

            var weighted:MovieClip = this.tilted(130, 20);
            weighted.graphics.beginBitmapFill(tile, null, false, false);
            weighted.graphics.drawTriangles(Vector.<Number>([0, 0, 80, 0, 0, 80]), null,
                Vector.<Number>([0, 0, 1, 1, 0, 2, 0, 1, 4]));
            weighted.graphics.endFill();

            var orange:BitmapData = new BitmapData(2, 2, false, 0xff8800);
            var crossing:MovieClip = this.projected([
                250, 200, 250, 0, 0, 1, 0, 0, 0, 0, 1, 0, 20, 0, -250, 1
            ]);
            crossing.graphics.beginBitmapFill(orange);
            crossing.graphics.drawTriangles(Vector.<Number>([-1, -20, 4, -20, -1, 20, 4, 20]),
                order, Vector.<Number>([0, 0, 1, 0, 0, 1, 1, 1]));
            crossing.graphics.endFill();

            var behind:MovieClip = this.projected([
                1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 200, 20, -500, 1
            ]);
            behind.graphics.beginBitmapFill(orange);
            behind.graphics.drawTriangles(Vector.<Number>([0, 0, 40, 0, 0, 40]), null,
                Vector.<Number>([0, 0, 1, 0, 0, 1]));
            behind.graphics.endFill();
            tile.setPixel(1, 1, 0xffee00);
            trace("projective mesh ready");
        }


        // EN: Anchor the projected origin at the requested screen coordinates.
        // RU: Закрепить начало проекции в заданной точке экрана.
        private function tilted(left:Number, top:Number):MovieClip
        {
            return this.projected([
                1 + left / 100, top / 100, 2.5, 0, 0, 1, 0, 0,
                0, 0, 1, 0, left, top, 0, 1
            ]);
        }


        // EN: Use a common focal distance and a model-specific transform.
        // RU: Задать общее фокусное расстояние и собственную матрицу модели.
        private function projected(data:Array):MovieClip
        {
            var clip:MovieClip = new MovieClip();
            this.addChild(clip);
            clip.transform.perspectiveProjection = new PerspectiveProjection();
            var camera:PerspectiveProjection = clip.transform.perspectiveProjection;
            camera.focalLength = 250;
            camera.projectionCenter = new Point(0, 0);
            clip.transform.matrix3D = new Matrix3D(Vector.<Number>(data));
            return clip;
        }
    }
}
