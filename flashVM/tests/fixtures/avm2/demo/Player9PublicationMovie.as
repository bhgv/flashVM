/* Copyright (c) 2026 bhgv
 * EN: Publish typed capture sources to an explicitly admitted RTMP host.
 * RU: Публиковать типизированные источники через явно разрешённый хост RTMP.
 */
package demo
{
    import flash.display.MovieClip;
    import flash.events.ActivityEvent;
    import flash.events.Event;
    import flash.events.NetStatusEvent;
    import flash.events.StatusEvent;
    import flash.media.Camera;
    import flash.media.Microphone;
    import flash.media.SoundTransform;
    import flash.media.Video;
    import flash.net.NetConnection;
    import flash.net.NetStream;

    public final class Player9PublicationMovie extends MovieClip
    {
        private var session:NetConnection;
        private var stream:NetStream;
        private var microphone:Microphone;
        private var active:Boolean;
        private var camera:Camera;
        private var view:Video;
        private var receiving:Boolean;
        private var paced:Boolean;


        /* EN: Connect to the test host through the owner transport.
         * RU: Соединиться с тестовым хостом через транспорт владельца. */
        public function Player9PublicationMovie()
        {
            session = new NetConnection();
            session.addEventListener(NetStatusEvent.NET_STATUS, connected);
            session.connect("rtmp://127.0.0.1:1935/app");
        }


        /* EN: Bind the two granted capture sources after the host accepts the session.
         * RU: Связать оба выданных источника после подтверждения сессии хостом. */
        private function connected(event:NetStatusEvent):void
        {
            trace("session", event.info.code, session.connected);
            if (session.connected)
            {
                stream = new NetStream(session);
                microphone = Microphone.getMicrophone();
                microphone.rate = 22;
                trace("monitor default", microphone.soundTransform.volume);
                var mix:SoundTransform = new SoundTransform(0.5);
                mix.rightToRight = 0.25;
                microphone.soundTransform = mix;
                mix.volume = 0;
                var detached:SoundTransform = microphone.soundTransform;
                detached.rightToRight = 0;
                trace("monitor mix", microphone.soundTransform.volume, microphone.soundTransform.rightToRight);
                microphone.setLoopBack();
                microphone.addEventListener(ActivityEvent.ACTIVITY, activity);
                microphone.addEventListener(StatusEvent.STATUS, microphoneStatus);
                stream.attachAudio(microphone);
                camera = Camera.getCamera();
                trace("defaults", camera.bandwidth, camera.quality, camera.keyFrameInterval, camera.loopback);
                camera.setKeyFrameInterval(3);
                camera.setQuality(0, 50);
                camera.setLoopback(true);
                trace("encoding", camera.bandwidth, camera.quality, camera.keyFrameInterval, camera.loopback);
                view = new Video(2, 2);
                view.attachCamera(camera);
                addChild(view);
                stream.attachCamera(camera);
                stream.addEventListener(NetStatusEvent.NET_STATUS, published);
                stream.publish("fixture", "live");
            }
        }


        /* EN: Send a named AMF0 data message only after publication is accepted.
         * RU: Передать именованное сообщение AMF0 только после принятия публикации. */
        private function published(event:NetStatusEvent):void
        {
            if (receiving)
            {
                if (event.info.code == "NetStream.Play.Start")
                {
                    stream.pause();
                    trace("live", stream.liveDelay);
                    stream.bufferTime = 1;
                    trace("buffered", stream.liveDelay);
                }
                return;
            }
            trace("publication", event.info.code, event.target === stream);
            if (event.info.code == "NetStream.Publish.Start")
            {
                stream.send("fixture", 17);
                addEventListener(Event.ENTER_FRAME, tick);
            }
        }


        /* EN: Observe the state changes from native PCM delivery and mute.
         * RU: Наблюдать изменения состояния после поступления PCM и остановки захвата. */
        private function activity(event:ActivityEvent):void
        {
            active = event.activating;
            trace("activity", active, event.target === microphone, Math.round(microphone.activityLevel));
        }


        /* EN: Check microphone mute transitions. / RU: Проверить переходы muted микрофона. */
        private function microphoneStatus(event:StatusEvent):void
        {
            trace("microphone status", event.code, microphone.muted);
        }


        /* EN: Withdraw the publication once both capture sources have been serviced by the owner.
         * RU: Закрыть публикацию после обслуживания обоих источников владельцем. */
        private function tick(event:Event):void
        {
            if (paced)
            {
                microphone.setLoopBack(false);
                stream.close();
                trace("closed", stream.liveDelay);
                session.close();
                removeEventListener(Event.ENTER_FRAME, tick);
            }
            else if (receiving)
            {
                stream.close();
                stream.bufferTime = 0;
                stream.play("incoming", -1);
                paced = true;
            }
            else if (active)
            {
                microphone.soundTransform = new SoundTransform(0.25);
                camera.setLoopback();
                camera.setQuality(1, 100);
                trace("raw", camera.loopback, camera.bandwidth, camera.quality);
                receiving = true;
            }
        }
    }
}
