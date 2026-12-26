/* Copyright (c) 2026 bhgv
 * EN: Real SWF10 visual fixture with perspective, viewport and mask.
 * RU: Реальный SWF10 визуальный тест перспективы, viewport и маски.
 */
package
{
    import flash.display.MovieClip;
    import flash.geom.Matrix3D;
    import flash.geom.PerspectiveProjection;
    import flash.geom.Point;
    import flash.geom.Rectangle;

    public class SpatialRenderTutorial extends MovieClip
    {
        public function SpatialRenderTutorial()
        {
            super();

            var back:MovieClip = new MovieClip();
            addChild(back);
            rectangle(back, 320, 240, 0x112233);

            // EN: Parent maps local (x,y) to Stage (80+x/2,80+y/2).
            // RU: Предок отображает (x,y) в сцену (80+x/2,80+y/2).
            var container:MovieClip = new MovieClip();
            addChild(container);
            container.x = 140;
            container.y = 140;
            container.z = 250;
            camera(container, 20, 20);
            container.scrollRect = new Rectangle(0, 0, 60, 60);
            var panel:MovieClip = new MovieClip();
            container.addChild(panel);
            rectangle(panel, 100, 100, 0xcc3344);

            // EN: Mask is independent; its projection gives x=90..120, y=80..100.
            // RU: Маска независима; проекция даёт x=90..120, y=80..100.
            var stencil:MovieClip = new MovieClip();
            addChild(stencil);
            stencil.x = 160;
            stencil.y = 140;
            stencil.z = 250;
            camera(stencil, 20, 20);
            rectangle(stencil, 60, 40, 0xffffff);
            panel.mask = stencil;

            // EN: Tilted plane: projection (220+x,150+y)/(1+x/100).
            // RU: Наклонная плоскость: проекция (220+x,150+y)/(1+x/100).
            var tilted:MovieClip = new MovieClip();
            addChild(tilted);
            camera(tilted, 0, 0);
            tilted.transform.matrix3D = new Matrix3D(Vector.<Number>([
                1, 0, 2.5, 0,
                0, 1, 0, 0,
                0, 0, 1, 0,
                220, 150, 0, 1
            ]));
            tilted.graphics.beginFill(0xffaa11);
            tilted.graphics.moveTo(0, 0);
            tilted.graphics.lineTo(100, 0);
            tilted.graphics.curveTo(120, 25, 100, 50);
            tilted.graphics.lineTo(0, 50);
            tilted.graphics.lineTo(0, 0);
            tilted.graphics.endFill();

            // EN: A plane behind the eye must not paint its old affine position.
            // RU: Плоскость за глазом не рисуется в прежней affine-позиции.
            var hidden:MovieClip = new MovieClip();
            addChild(hidden);
            hidden.x = 220;
            hidden.y = 40;
            hidden.z = -300;
            camera(hidden, 20, 20);
            rectangle(hidden, 40, 40, 0x00ff00);

            // EN: Eye-crossing filled rectangle has finite visible coverage:
            // Stage (250+20/x,200+y/x), clipped to the device.
            // RU: Пересекающий глаз прямоугольник имеет конечное покрытие:
            // сцена (250+20/x,200+y/x), отсечение по устройству.
            var crossing:MovieClip = new MovieClip();
            addChild(crossing);
            camera(crossing, 0, 0);
            crossing.transform.matrix3D = new Matrix3D(Vector.<Number>([
                250, 200, 250, 0,
                0, 1, 0, 0,
                0, 0, 1, 0,
                20, 0, -250, 1
            ]));
            crossing.graphics.beginFill(0x118877);
            crossing.graphics.drawRect(-1, -20, 5, 40);
            crossing.graphics.endFill();

            // EN: Transparent paint defines an opaque background envelope.
            // RU: Прозрачная заливка задаёт границы непрозрачного фона.
            var backing:MovieClip = new MovieClip();
            addChild(backing);
            backing.x = 60;
            backing.y = 60;
            backing.z = 250;
            camera(backing, 20, 20);
            backing.opaqueBackground = 0x663399;
            backing.graphics.beginFill(0xffffff, 0);
            backing.graphics.drawRect(0, 0, 40, 40);
            backing.graphics.endFill();

            // EN: Ordinary 2D sibling remains unchanged.
            // RU: Обычный плоский сосед сохраняется.
            var flat:MovieClip = new MovieClip();
            addChild(flat);
            flat.x = 10;
            flat.y = 10;
            rectangle(flat, 20, 20, 0x3366cc);
            trace("ready");
        }

        // EN: Attach a fixed 250-pixel logical camera.
        // RU: Привязать фиксированную логическую камеру с фокусом 250.
        private function camera(clip:MovieClip, x:Number, y:Number):void
        {
            clip.transform.perspectiveProjection = new PerspectiveProjection();
            var p:PerspectiveProjection = clip.transform.perspectiveProjection;
            p.focalLength = 250;
            p.projectionCenter = new Point(x, y);
        }

        // EN: Closed solid fill. / RU: Замкнутая одноцветная заливка.
        private function rectangle(clip:MovieClip, w:Number, h:Number, rgb:uint):void
        {
            clip.graphics.beginFill(rgb);
            clip.graphics.drawRect(0, 0, w, h);
            clip.graphics.endFill();
        }
    }
}
