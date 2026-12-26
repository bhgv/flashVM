/* Copyright (c) 2026 bhgv
 * EN: A colored curved stroke on a receding plane.
 * RU: Цветная криволинейная обводка на уходящей в глубину плоскости.
 */
package
{
    import flash.display.MovieClip;
    import flash.geom.Matrix3D;
    import flash.geom.PerspectiveProjection;
    import flash.geom.Point;

    public class ProjectiveStrokeTutorial extends MovieClip
    {
        public function ProjectiveStrokeTutorial()
        {
            super();
            var card:MovieClip = new MovieClip();
            addChild(card);

            // EN: Set a new camera and a local plane whose depth grows with x.
            // RU: Установить камеру и плоскость, глубина которой растёт по x.
            card.transform.perspectiveProjection = new PerspectiveProjection();
            var p:PerspectiveProjection = card.transform.perspectiveProjection;
            p.focalLength = 100;
            p.projectionCenter = new Point(0,0);
            card.transform.matrix3D = new Matrix3D(Vector.<Number>([
                1.4,0.6,1,0, 0,1,0,0, 0,0,1,0, 40,60,0,1
            ]));

            // EN: A 12-pixel local pen becomes thinner at the distant end.
            // RU: Локальное перо 12 пикселей сужается на дальнем конце.
            card.graphics.lineStyle(12, 0x2266ee, 1, false, "normal", "round", "round");
            card.graphics.moveTo(0,0);
            card.graphics.curveTo(40,-30,80,0);
            card.graphics.lineTo(120,0);
            // EN: Contrast a green screen-width pen below the local-width curve.
            // RU: Сравнить зелёное экранное перо ниже кривой локальной ширины.
            card.graphics.lineStyle(12, 0x22aa44, 1, false, "none", "round", "round");
            card.graphics.moveTo(0,40);
            card.graphics.curveTo(40,10,80,40);
            card.graphics.lineTo(120,40);
            // EN: Compare a point inside the screen pen and a point outside it.
            // RU: Сравнить точку внутри экранного пера и точку вне его.
            trace("screen stroke hits|" + card.hitTestPoint(90,85,true) + "|" +
                card.hitTestPoint(90,88,true));
            trace("projective stroke tutorial ready");
        }
    }
}
