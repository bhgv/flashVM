// Copyright (c) 2026 bhgv
// EN: Stage-owned handles, copied viewport, attachment and retirement.
// RU: Объекты Stage, копия viewport, привязка и завершение.
package
{
    import flash.display.MovieClip;
    import flash.errors.IllegalOperationError;
    import flash.events.Event;
    import flash.events.EventDispatcher;
    import flash.events.StageVideoAvailabilityEvent;
    import flash.events.StageVideoEvent;
    import flash.geom.Rectangle;
    import flash.geom.Point;
    import flash.media.StageVideo;
    import flash.media.Camera;
    import flash.net.NetConnection;
    import flash.net.NetStream;
    import flash.utils.getDefinitionByName;


    // EN: Observe distinct owner presentation boundaries selected by the native test.
    // RU: Наблюдать отдельные границы вывода владельца, заданные нативным тестом.
    public final class StageVideoObjectsMovie extends MovieClip
    {
        private var first:*; // EN: Original plane zero. RU: Исходная плоскость 0.
        private var second:*; // EN: Original plane one. RU: Исходная плоскость 1.
        private var replacement:*; // EN: New plane one after shrink. RU: Новая плоскость 1 после уменьшения.
        private var retained:Vector.<StageVideo>; // EN: Original snapshot. RU: Исходный снимок.
        private var stream:NetStream; // EN: Retain across host detach. RU: Удержать после отвязки хостом.
        private var cameraPlane:*; // EN: New plane after retirement. RU: Новая плоскость после удаления.
        private var camera:Camera; // EN: Retain the old Camera after revocation. RU: Сохранить камеру после отзыва.
        private var phase:int; // EN: Owner render count. RU: Число выводов.


        // EN: Read two configured planes and set up one detached stream.
        // RU: Прочитать две настроенные плоскости и подготовить один поток.
        public function StageVideoObjectsMovie()
        {
            super();
            stop();
            retained = stage.stageVideos;
            first = retained[0];
            second = retained[1];
            trace("list", retained.length, retained.fixed, first is StageVideo,
                first is EventDispatcher, first === stage.stageVideos[0],
                first !== second, getDefinitionByName("flash.media::StageVideo") === StageVideo);
            var view:Rectangle = new Rectangle(3, 4, 50, 40);
            first.viewPort = view;
            first.depth = -3;
            view.x = 999;
            var copy:Rectangle = first.viewPort;
            copy.width = 1;
            var rejected:Boolean = false;
            var readonly:Boolean = false;
            try
            {
                first.viewPort = new Rectangle(3, 4, -1, 50);
            }
            catch (error:ArgumentError)
            {
                rejected = true;
            }
            try
            {
                first.videoWidth = 100;
            }
            catch (error2:ReferenceError)
            {
                readonly = true;
            }
            var actual:Rectangle = first.viewPort;
            trace("view", actual.x, actual.y, actual.width, actual.height, first.depth,
                first.videoWidth, first.videoHeight, rejected, readonly);
            verifySampling();
            var connection:NetConnection = new NetConnection();
            connection.connect(null);
            stream = new NetStream(connection);
            stream.bufferTime = 0.1;
            first.attachNetStream(stream);
            stream.play("clip.flv");
            retained[0] = null;
            trace("independent", retained[0] === null, stage.stageVideos[0] === first);
            // EN: The original plane remains owned by Stage even after editing the copy.
            // RU: После изменения копии исходная плоскость остаётся у Stage.
            first.addEventListener(StageVideoEvent.RENDER_STATE, onState);
            second.addEventListener(StageVideoEvent.RENDER_STATE, onState);
            stage.addEventListener(StageVideoAvailabilityEvent.STAGE_VIDEO_AVAILABILITY, onAvailability);
            addEventListener(Event.RENDER, onRender);
            // EN: Wait for a software frame before starting the render-phase exercise.
            // RU: Дождаться программного кадра до проверки фаз render.
        }


        // EN: Read copied Points, set a crop, and verify atomic range/type rejection.
        // RU: Читать копии Point, задать crop, проверить атомарность ошибок диапазона/типа.
        private function verifySampling():void
        {
            var initialPan:Point = first.pan;
            var initialZoom:Point = first.zoom;
            var pan:Point = new Point(-0.5, 0.25);
            var zoom:Point = new Point(2, 3);
            first.pan = pan;
            first.zoom = zoom;
            pan.x = 1;
            zoom.y = 8;
            var panCopy:Point = first.pan;
            panCopy.x = 0;
            var panRejected:Boolean = false;
            var zoomRejected:Boolean = false;
            var typeRejected:Boolean = false;
            var colorReadonly:Boolean = false;
            try
            {
                first.pan = new Point(1, -2);
            }
            catch (badPan:RangeError)
            {
                panRejected = true;
            }
            try
            {
                first.zoom = new Point(4, NaN);
            }
            catch (badZoom:RangeError)
            {
                zoomRejected = true;
            }
            try
            {
                first.pan = new Rectangle();
            }
            catch (badType:TypeError)
            {
                typeRejected = true;
            }
            var spaces:Vector.<String> = first.colorSpaces;
            spaces.fixed = false;
            spaces.push("not-a-capability");
            try
            {
                first.colorSpaces = spaces;
            }
            catch (badColor:ReferenceError)
            {
                colorReadonly = true;
            }
            trace("sampling", initialPan.x, initialPan.y, initialZoom.x, initialZoom.y,
                first.pan.x, first.pan.y, first.zoom.x, first.zoom.y, panRejected,
                zoomRejected, typeRejected, colorReadonly, first.colorSpaces.length === 0);
        }


        // EN: Verify typed state, target and truthful unknown color metadata.
        // RU: Проверить тип события, получателя и неизвестные цветовые метаданные.
        private function onState(event:StageVideoEvent):void
        {
            var name:String = event.target === first ? "first" :
                event.target === second ? "second" : "replacement";
            trace("state", name, event.status, event.colorSpace === null,
                event.target === event.currentTarget, event.bubbles, event.cancelable);
            if (phase === 0 && event.target === first && event.status === StageVideoEvent.RENDER_STATUS_SOFTWARE)
            {
                stage.invalidate();
            }
        }


        // EN: Only pool removal wakes the third ordinary render phase.
        // RU: Только удаление пула запускает третью обычную фазу render.
        private function onAvailability(event:StageVideoAvailabilityEvent):void
        {
            if (phase === 2 && event.availability === "unavailable")
            {
                stage.invalidate();
            }
        }


        // EN: Return true when a stale handle cannot expose native placement.
        // RU: Вернуть true, если устаревший объект не может читать размещение.
        private function stale(handle:*):Boolean
        {
            try
            {
                var value:Rectangle = handle.viewPort;
            }
            catch (error:IllegalOperationError)
            {
                try
                {
                    handle.attachNetStream(null);
                }
                catch (attachment:IllegalOperationError)
                {
                    return true;
                }
            }
            return false;
        }


        // EN: Observe owner-rendered camera pictures, mute and explicit revocation.
        // RU: Наблюдать кадры камеры, mute и явный отзыв на границе вывода.
        private function onCameraState(event:StageVideoEvent):void
        {
            trace("camera-state", event.status, event.colorSpace === null,
                event.target === cameraPlane, cameraPlane.videoWidth, cameraPlane.videoHeight);
            if (event.status === StageVideoEvent.RENDER_STATUS_UNAVAILABLE && Camera.getCamera() === null)
            {
                var rejected:Boolean = false;
                try
                {
                    cameraPlane.attachCamera(camera);
                }
                catch (error:IllegalOperationError)
                {
                    rejected = true;
                }
                trace("revoked", rejected, Camera.getCamera() === null);
            }
        }


        // EN: Compare each current pool with retained handles across shrink/growth.
        // RU: Сравнить пул с сохранёнными объектами после уменьшения/роста.
        private function onRender(event:Event):void
        {
            ++phase;
            var planes:Vector.<StageVideo> = stage.stageVideos;
            if (phase === 1)
            {
                trace("shrink", planes.length, planes[0] === first, stale(second), retained.length,
                    first.videoWidth, first.videoHeight);
            }
            else if (phase === 2)
            {
                replacement = planes[1];
                replacement.addEventListener(StageVideoEvent.RENDER_STATE, onState);
                trace("grow", planes.length, planes[0] === first, replacement !== second, stale(second));
                first.attachNetStream(null);
                return; // EN: Observe the detach before zero planes. RU: Наблюдать отвязку до нуля.
            }
            else if (phase === 3)
            {
                trace("zero", planes.length, stale(first), stale(replacement));
            }
            else if (phase === 4)
            {
                cameraPlane = planes[0];
                trace("again", planes.length, cameraPlane !== first, stale(first),
                    cameraPlane.pan.x, cameraPlane.pan.y, cameraPlane.zoom.x, cameraPlane.zoom.y);
                camera = Camera.getCamera("Fixture Video");
                cameraPlane.viewPort = new Rectangle(3, 4, 4, 4);
                cameraPlane.attachCamera(camera);
                cameraPlane.addEventListener(StageVideoEvent.RENDER_STATE, onCameraState);
                var mismatch:Boolean = false;
                try
                {
                    cameraPlane.attachCamera(stream);
                }
                catch (badType:TypeError)
                {
                    mismatch = true;
                }
                trace("camera attached", camera !== null, cameraPlane.videoWidth, cameraPlane.videoHeight, mismatch);
                return;
            }
            if (phase < 4)
            {
                stage.invalidate();
            }
        }
    }
}
