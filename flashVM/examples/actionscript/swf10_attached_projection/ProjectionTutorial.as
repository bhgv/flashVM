/* Copyright (c) 2026 bhgv
 * EN: Observe a local camera, independent source and synchronized proxies.
 * RU: Наблюдать локальную камеру, отдельный источник и связанные обёртки.
 */
package
{
    import flash.display.MovieClip;
    import flash.geom.PerspectiveProjection;
    import flash.geom.Point;
    import flash.geom.Matrix3D;

    public class ProjectionTutorial extends MovieClip
    {
        public function ProjectionTutorial()
        {
            super();

            // EN: The document and Stage have separate default cameras.
            // RU: Документ и Stage имеют отдельные камеры по умолчанию.
            trace("default centers", transform.perspectiveProjection.projectionCenter.x,
                  stage.transform.perspectiveProjection.projectionCenter.x);

            var child:MovieClip = new MovieClip();
            addChild(child);
            trace("no camera", child.transform.perspectiveProjection == null);

            // EN: Copy the source settings; no Matrix3D is attached.
            // RU: Копируем параметры источника; Matrix3D не прикрепляется.
            var source:PerspectiveProjection = new PerspectiveProjection();
            source.fieldOfView = 90;
            source.projectionCenter = new Point(40, 30);
            child.transform.perspectiveProjection = source;

            var first:PerspectiveProjection = child.transform.perspectiveProjection;
            var second:PerspectiveProjection = child.transform.perspectiveProjection;
            trace("copied", first !== source, first !== second,
                  Math.round(first.focalLength), Math.round(source.focalLength));

            // EN: Both proxies see local modifications; the original is independent.
            // RU: Обе обёртки видят изменения; источник независим.
            first.focalLength = 80;
            second.projectionCenter = new Point(10, 20);
            trace("linked", Math.round(second.fieldOfView), first.projectionCenter.x,
                  first.projectionCenter.y, source.fieldOfView);
            var numeric:Matrix3D = first.toMatrix3D();
            trace("numeric", numeric.rawData[0], child.transform.matrix3D == null);

            // EN: Clear only the camera and release the child from the tree.
            // RU: Удаляем только камеру и отсоединяем потомка от дерева.
            child.transform.perspectiveProjection = null;
            trace("cleared", child.transform.perspectiveProjection == null);
            removeChild(child);
        }
    }
}
