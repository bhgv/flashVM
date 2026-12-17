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
    import flash.net.NetConnection;
    import flash.net.NetStream;

    public final class Player9PublicationMovie extends MovieClip
    {
        private var session:NetConnection;
        private var stream:NetStream;
        private var microphone:Microphone;
        private var active:Boolean;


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
                microphone.addEventListener(ActivityEvent.ACTIVITY, activity);
                microphone.addEventListener(StatusEvent.STATUS, microphoneStatus);
                stream.attachAudio(microphone);
                stream.attachCamera(Camera.getCamera());
                stream.addEventListener(NetStatusEvent.NET_STATUS, published);
                stream.publish("fixture", "live");
            }
        }


        /* EN: Send a named AMF0 data message only after publication is accepted.
         * RU: Передать именованное сообщение AMF0 только после принятия публикации. */
        private function published(event:NetStatusEvent):void
        {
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
            if (active)
            {
                stream.close();
                session.close();
                removeEventListener(Event.ENTER_FRAME, tick);
            }
        }
    }
}
