/* Copyright (c) 2026 bhgv
 * EN: Select real incoming FLV tracks and observe decoded and presented video.
 * RU: Выбирать входные дорожки FLV и сверять декодированное и показанное видео.
 */
package demo
{
    import flash.display.BitmapData;
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.media.SoundTransform;
    import flash.media.Video;
    import flash.net.NetConnection;
    import flash.net.NetStream;

    public final class Player9StreamTracksMovie extends MovieClip
    {
        private var stream:NetStream;
        private var video:Video;
        private var state:int;
        private var held:Number;


        /* EN: Connect to the normal FLV data path with only audio selected at first.
         * RU: Подключиться к штатному получению FLV, сначала включив только звук. */
        public function Player9StreamTracksMovie()
        {
            var connection:NetConnection = new NetConnection();
            connection.connect(null);
            stream = new NetStream(connection);
            var routing:SoundTransform = stream.soundTransform;
            routing.volume = 0.5;
            routing.leftToLeft = 0.5;
            stream.soundTransform = routing;
            routing.volume = 1;
            trace("track routing", stream.soundTransform.volume, stream.soundTransform.leftToLeft);
            video = new Video(3, 3);
            addChild(video);
            video.attachNetStream(stream);
            stream.receiveVideoFPS(0);
            addEventListener(Event.ENTER_FRAME, tick);
            stream.play("tracks.flv");
        }


        /* EN: Check the actual painted pixel of the attached Video.
         * RU: Проверить закрашенный пиксель вывода присоединённого Video. */
        private function picture():Boolean
        {
            var pixel:BitmapData = new BitmapData(1, 1, true, 0);
            pixel.draw(video);
            return (pixel.getPixel32(0, 0) >>> 24) != 0;
        }


        /* EN: Wait for decoded input, then exercise both output gates and cadence.
         * RU: Дождаться декодирования, затем проверить переключение дорожек и частоту кадров. */
        private function tick(event:Event):void
        {
            if (state == 0 && stream.decodedFrames > 0 && stream.time > 0.02)
            {
                trace("audio only", stream.audioCodec, stream.videoCodec, picture(), stream.currentFPS);
                stream.soundTransform = new SoundTransform(0.75);
                stream.receiveAudio(false);
                held = stream.time;
                ++state;
            }
            else if (state == 1)
            {
                trace("held without tracks", stream.time == held);
                stream.receiveVideo(true);
                trace("restored video", picture());
                stream.receiveVideoFPS(2);
                ++state;
            }
            else if (state == 2 && stream.currentFPS > 0)
            {
                trace("display cadence", stream.currentFPS <= 2.01, stream.decodedFrames >= 3);
                stream.receiveVideo(false);
                trace("hidden video", picture(), stream.currentFPS);
                stream.receiveVideoFPS(1);
                trace("resumed video", picture());
                stream.close();
                removeEventListener(Event.ENTER_FRAME, tick);
            }
        }
    }
}
