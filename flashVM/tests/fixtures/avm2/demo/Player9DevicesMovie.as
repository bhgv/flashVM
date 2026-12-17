/* Copyright (c) 2026 bhgv
 * EN: Exercise named capture sources with owner-supplied frames and actual Video attachment.
 * RU: Проверить именованные источники с кадрами от владельца и подключением Video.
 */
package demo
{
    import flash.display.MovieClip;
    import flash.events.ActivityEvent;
    import flash.events.Event;
    import flash.events.StatusEvent;
    import flash.media.Camera;
    import flash.media.Microphone;
    import flash.media.Video;

    public final class Player9DevicesMovie extends MovieClip
    {
        private var camera:Camera;
        private var video:Video;
        private var samples:int;


        /* EN: Use both default and explicit capture selectors and configure the granted devices.
         * RU: Выбрать источники по умолчанию и явно, затем настроить выданные устройства. */
        public function Player9DevicesMovie()
        {
            camera = Camera.getCamera("Fixture Video");
            var mic:Microphone = Microphone.getMicrophone(-1);
            if (camera === null || mic === null)
            {
                throw new Error("Missing host capture sources");
            }
            trace("camera", Camera.getCamera() === camera, Camera.getCamera("missing") === null,
                camera.name, camera.index, camera.muted, camera.currentFPS);
            trace("mic", Microphone.getMicrophone() === mic, Microphone.getMicrophone(1) === null,
                mic.name, mic.index, mic.muted, mic.activityLevel);
            camera.setMode(8, 6, 25, false);
            trace("motion defaults", camera.activityLevel, camera.motionLevel, camera.motionTimeout);
            camera.setMotionLevel(20, 20);
            trace("motion controls", camera.motionLevel, camera.motionTimeout);
            mic.gain = 72;
            mic.rate = 22;
            mic.setSilenceLevel(37, 875);
            trace("settings", camera.fps, mic.gain, mic.rate, mic.silenceLevel, mic.silenceTimeout);
            video = new Video(8, 6);
            addChild(video);
            video.attachCamera(camera);
            camera.addEventListener(StatusEvent.STATUS, status);
            camera.addEventListener(ActivityEvent.ACTIVITY, motion);
            addEventListener(Event.ENTER_FRAME, sample);
        }


        /* EN: Read normalized motion from the same camera that dispatched the event.
         * RU: Прочитать нормализованное движение с камеры, отправившей событие. */
        private function motion(event:ActivityEvent):void
        {
            trace("motion event", event.activating, Math.round(camera.activityLevel), event.target === camera);
        }


        /* EN: Read both sizes after publication. Clear without detaching, then detach on mute.
         * RU: Прочитать размеры после публикации, очистить без отвязки и отвязать при остановке. */
        private function status(event:StatusEvent):void
        {
            trace("capture", event.code, event.target === camera, camera.muted, camera.width, camera.height,
                video.videoWidth, video.videoHeight);
        }


        /* EN: Sample live cadence, clear the rendered picture and finally release the camera.
         * RU: Измерить частоту кадров, очистить рисунок и в конце отвязать камеру. */
        private function sample(event:Event):void
        {
            if (camera.muted)
            {
                return;
            }
            ++samples;
            if (samples == 1)
            {
                trace("capture rate", Math.round(camera.currentFPS));
                video.clear();
            }
            else
            {
                video.attachCamera(null);
                removeEventListener(Event.ENTER_FRAME, sample);
                trace("detached", camera.muted);
            }
        }
    }
}
