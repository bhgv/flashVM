// Copyright (c) 2026 bhgv
// EN: Independent camera assignment versus live proxy synchronization.
// RU: Независимое назначение камеры и синхронизация живых обёрток.
package
{
    import flash.display.MovieClip;
    import flash.display.Shape;
    import flash.geom.PerspectiveProjection;
    import flash.geom.Point;

    public class AttachedProjectionMovie extends MovieClip
    {
        public function AttachedProjectionMovie()
        {
            super();
            var rootCamera:PerspectiveProjection = transform.perspectiveProjection;
            var stageCamera:PerspectiveProjection = stage.transform.perspectiveProjection;
            trace("root", rootCamera.fieldOfView, Math.round(rootCamera.focalLength),
                  rootCamera.projectionCenter.x, rootCamera.projectionCenter.y);
            trace("stage", stageCamera.fieldOfView, Math.round(stageCamera.focalLength),
                  stageCamera.projectionCenter.x, stageCamera.projectionCenter.y);

            var clip:Shape = new Shape();
            addChild(clip);
            trace("absent", clip.transform.perspectiveProjection == null, clip.transform.matrix3D == null);
            var source:PerspectiveProjection = new PerspectiveProjection();
            source.fieldOfView = 90;
            source.projectionCenter = new Point(12.5, 34.75);
            clip.transform.perspectiveProjection = source;

            var a:PerspectiveProjection = clip.transform.perspectiveProjection;
            var b:PerspectiveProjection = clip.transform.perspectiveProjection;
            trace("copy", a !== b, a !== source, Math.round(a.focalLength), Math.round(source.focalLength),
                  clip.transform.matrix3D == null);
            source.fieldOfView = 100;
            trace("source independent", a.fieldOfView, source.fieldOfView);
            a.fieldOfView = 60;
            trace("linked", b.fieldOfView, Math.round(b.focalLength));
            b.focalLength = 80;
            trace("focus", Math.round(a.fieldOfView), a.focalLength, a.toMatrix3D().rawData[0]);

            var point:Point = a.projectionCenter;
            point.x = 999;
            trace("center copy", b.projectionCenter.x, b.projectionCenter.y);
            a.projectionCenter = new Point(-3.25, 4.5);
            trace("center linked", b.projectionCenter.x, b.projectionCenter.y);
            var other:Shape = new Shape();
            other.transform.perspectiveProjection = a;
            a.fieldOfView = 90;
            trace("copy proxy", a.focalLength, other.transform.perspectiveProjection.focalLength);
            trace("fixed", "perspectiveProjection" in clip.transform,
                  clip.transform.hasOwnProperty("perspectiveProjection"),
                  clip.transform.propertyIsEnumerable("perspectiveProjection"));

            try
            {
                a.fieldOfView = 0;
            }
            catch (e:ArgumentError)
            {
                trace("field error", e.errorID, a.fieldOfView);
            }
            try
            {
                a.focalLength = Number.POSITIVE_INFINITY;
            }
            catch (e:ArgumentError)
            {
                trace("focus error", e.errorID, a.focalLength);
            }
            try
            {
                a.projectionCenter = new Point(Number.NaN, 0);
            }
            catch (e:ArgumentError)
            {
                trace("center error", e.errorID, a.projectionCenter.x);
            }
            clip.transform.perspectiveProjection = null;
            a.fieldOfView = 45;
            trace("cleared proxy", clip.transform.perspectiveProjection == null, a.fieldOfView);
            clip.transform.perspectiveProjection = source;
            trace("new camera", a.fieldOfView, b.fieldOfView);

            stage.transform.perspectiveProjection = source;
            trace("stage separate", stageCamera.fieldOfView, rootCamera.fieldOfView);
            stage.transform.perspectiveProjection = null;
            transform.perspectiveProjection = source;
            trace("root separate", rootCamera.fieldOfView, stageCamera.fieldOfView);
            transform.perspectiveProjection = null;
            trace("defaults restored", rootCamera.fieldOfView, rootCamera.projectionCenter.x,
                  stageCamera.fieldOfView, stageCamera.projectionCenter.x);

            // EN: A coercion callback can replace the camera before a write.
            // RU: Callback приведения может заменить камеру до записи.
            var late:Object = a;
            var updated:PerspectiveProjection = new PerspectiveProjection();
            updated.projectionCenter = new Point(7, 9);
            late["fieldOfView"] = {valueOf: function():Number
            {
                clip.transform.perspectiveProjection = updated;
                return 70;
            }};
            trace("reentrant", b.fieldOfView, b.projectionCenter.x, b.projectionCenter.y);
            try
            {
                late["fieldOfView"] = {valueOf: function():Number { throw new Error("stop"); }};
            }
            catch (err:Error)
            {
                trace("coercion failed", b.fieldOfView);
            }
        }
    }
}
