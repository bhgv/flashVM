// Copyright (c) 2026 bhgv
// EN: Exercise async CPU Context3D creation, present, disposal and recreation.
// RU: Испытать отложенное создание CPU Context3D, показ, удаление и повторное создание.
package
{
    import flash.display.MovieClip;
    import flash.display.Stage3D;
    import flash.display3D.Context3D;
    import flash.display3D.Context3DRenderMode;
    import flash.events.Event;

    public final class Stage3DMovie extends MovieClip
    {
        private var plane:Stage3D; // Stable Stage-owned handle / постоянная плоскость Stage.
        private var previous:Context3D; // Retained old context / Удерживаемый старый контекст.
        private var calls:int = 0; // Owner completion count / Число событий владельца.

        // EN: Request a device; the creation event must not execute synchronously.
        // RU: Запросить устройство; событие создания не должно вызываться синхронно.
        public function Stage3DMovie()
        {
            super();
            stop();
            var planes:Vector.<Stage3D> = stage.stage3Ds;
            plane = planes[0];
            trace("initial", planes.length, planes.fixed, plane === stage.stage3Ds[0],
                  plane.context3D == null, plane.visible, plane.x, plane.y);
            plane.x = 3;
            plane.y = 4;
            plane.visible = false;
            trace("placement", plane.x, plane.y, plane.visible);
            plane.addEventListener(Event.CONTEXT3D_CREATE, created);
            plane.requestContext3D(Context3DRenderMode.SOFTWARE);
            // EN: A second request is delivered at the next owner boundary.
            // RU: Второй запрос доставляется на следующей границе владельца.
            plane.requestContext3D();
            trace("pending", plane.context3D == null);
        }

        // EN: Each event tests one owner-boundary transition and its context identity.
        // RU: Каждое событие проверяет один переход и идентичность контекста.
        private function created(event:Event):void
        {
            calls++;
            var ctx:Context3D = plane.context3D;
            trace("created", calls, event.target === plane, ctx.driverInfo == "Software (FlashVM CPU RGBA8)");
            if (calls == 1)
            {
                previous = ctx;
                ctx.configureBackBuffer(4, 3, 0, false);
                ctx.clear(2, -1, 0, 1);
                ctx.present();
                var rejected:Boolean = false;
                try
                {
                    ctx.configureBackBuffer(6, 5, 0, true);
                }
                catch (error:Error)
                {
                    rejected = true;
                }
                ctx.clear(0, 1, 0, 1);
                trace("red", ctx === previous, rejected);
            }
            else if (calls == 2)
            {
                ctx.present();
                plane.requestContext3D();
                trace("green", ctx === previous);
            }
            else if (calls == 3)
            {
                ctx.dispose(true);
                var retired:Boolean = false;
                try
                {
                    previous.present();
                }
                catch (error:Error)
                {
                    retired = true;
                }
                trace("disposed", plane.context3D == null, previous.driverInfo == "Disposed", retired);
            }
            else if (calls == 4)
            {
                ctx.configureBackBuffer(4, 3, 0, false);
                ctx.clear(0, 0, 1, 1);
                ctx.present();
                trace("blue", ctx !== previous, previous.driverInfo == "Disposed");
                plane.requestContext3D(Context3DRenderMode.AUTO);
            }
            else
            {
                ctx.dispose(false);
                trace("stopped", plane.context3D == null);
            }
        }
    }
}
