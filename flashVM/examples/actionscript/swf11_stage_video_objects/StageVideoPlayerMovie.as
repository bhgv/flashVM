// Copyright (c) 2026 bhgv
// EN: Verify the shared desktop CPU plane without a physical display or device.
// RU: Проверить общую CPU-плоскость desktop без физического экрана или устройства.
package
{
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.events.StageVideoAvailabilityEvent;
    import flash.geom.Rectangle;
    import flash.media.StageVideo;
    import flash.media.StageVideoAvailability;


    // EN: Assert player policy via ordinary native StageVideo events and geometry.
    // RU: Проверить политику плеера нативными событиями и геометрией StageVideo.
    public final class StageVideoPlayerMovie extends MovieClip
    {
        private var available:Boolean; // EN: Received owner notification. RU: Получено уведомление.


        // EN: Require one CPU-backed logical plane, not a hardware decoder.
        // RU: Требовать одну логическую CPU-плоскость, не аппаратный декодер.
        public function StageVideoPlayerMovie()
        {
            super();
            stop();
            var planes:Vector.<StageVideo> = stage.stageVideos;
            if (planes.length !== 1)
            {
                throw new Error("Desktop StageVideo plane count");
            }
            var plane:* = planes[0];
            plane.viewPort = new Rectangle(5, 6, 20, 10);
            if (plane.viewPort.x !== 5 || plane.viewPort.width !== 20)
            {
                throw new Error("Desktop StageVideo viewport");
            }
            stage.addEventListener(StageVideoAvailabilityEvent.STAGE_VIDEO_AVAILABILITY, onAvailability);
            addEventListener(Event.RENDER, onRender);
            stage.invalidate();
        }


        // EN: Save the owner availability before the render broadcast.
        // RU: Сохранить доступность владельца перед рассылкой render.
        private function onAvailability(event:StageVideoAvailabilityEvent):void
        {
            available = event.availability === StageVideoAvailability.AVAILABLE;
            if (!available)
            {
                throw new Error("Desktop StageVideo availability");
            }
        }


        // EN: Verify delivery order at the first successful desktop presentation.
        // RU: Проверить порядок доставки при первом успешном выводе desktop.
        private function onRender(event:Event):void
        {
            if (!available)
            {
                throw new Error("StageVideo availability must precede render");
            }
        }
    }
}
