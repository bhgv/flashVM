/* Copyright (c) 2026 bhgv
 * EN: Observe a progressively delivered FLV in a typed NetStream and attached Video.
 * RU: Сверить порционно полученный FLV в типизированном NetStream и связанном Video.
 */
package demo
{
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.events.NetStatusEvent;
    import flash.media.Video;
    import flash.net.NetConnection;
    import flash.net.NetStream;

    public final class Player9StreamMovie extends MovieClip
    {
        private var connection:NetConnection;
        private var stream:NetStream;
        private var video:Video;
        private var step:int;
        private var sought:Boolean;
        private var held:Number;


        /* EN: Connect locally, set a callback object and request the fixture stream.
         * RU: Соединиться локально, назначить объект обработчиков и запросить тестовый поток. */
        public function Player9StreamMovie()
        {
            connection = new NetConnection();
            connection.addEventListener(NetStatusEvent.NET_STATUS, connectionStatus);
            connection.connect(null);
            stream = new NetStream(connection);
            trace("default client", stream.client === stream);
            var client:Object = {onMetaData: metadata};
            stream.client = client;
            stream.bufferTime = 0.25;
            video = new Video(4, 4);
            addChild(video);
            video.attachNetStream(stream);
            stream.addEventListener(NetStatusEvent.NET_STATUS, streamStatus);
            addEventListener(Event.ENTER_FRAME, tick);
            stream.play("fixture.flv");
            trace("queued stream", stream.client === client, stream.bytesLoaded, stream.bytesTotal);
        }


        /* EN: Check both successful local connection and final teardown.
         * RU: Сверить локальное подключение и закрытие. */
        private function connectionStatus(event:NetStatusEvent):void
        {
            trace("connection status", event.info.code, event.target === connection, connection.connected);
        }


        /* EN: Pause at the first valid FLV tag and observe the committed seek.
         * RU: Встать на паузу после первого корректного тега и проверить выполненную перемотку. */
        private function streamStatus(event:NetStatusEvent):void
        {
            if (event.info.code == "NetStream.Play.Start")
            {
                stream.pause();
                trace("stream start", event.target === stream, stream.videoCodec, stream.bytesLoaded, stream.bytesTotal);
            }
            if (event.info.code == "NetStream.Seek.Notify")
            {
                sought = true;
                trace("seek", event.target === stream, stream.time);
            }
        }


        /* EN: Check a real AMF0 field received through the configured client.
         * RU: Сверить настоящее поле AMF0 из назначенного объекта обработчиков. */
        private function metadata(info:Object):void
        {
            trace("metadata", info.title);
        }


        /* EN: Advance the test after the source or playhead changes, independent of host timing granularity.
         * RU: Продолжить проверку после изменения источника или позиции, независимо от дискретности часов. */
        private function tick(event:Event):void
        {
            if (step == 0 && stream.bytesTotal > 0)
            {
                ++step;
                trace("complete", stream.bytesLoaded, stream.bytesTotal, stream.bufferLength > 1, video.videoWidth);
                stream.seek(1);
            }
            else if (step == 1 && sought)
            {
                ++step;
                trace("paused", stream.time == 1, video.videoHeight);
                stream.togglePause();
            }
            else if (step == 2 && stream.time > 1)
            {
                ++step;
                held = stream.time;
                stream.pause();
                trace("toggle advanced", held > 1);
            }
            else if (step == 3)
            {
                ++step;
                trace("held", stream.time == held);
                stream.resume();
            }
            else if (step == 4 && stream.time > held)
            {
                ++step;
                trace("resumed", stream.time > held);
                stream.close();
                video.attachNetStream(null);
                connection.close();
                removeEventListener(Event.ENTER_FRAME, tick);
            }
        }
    }
}
