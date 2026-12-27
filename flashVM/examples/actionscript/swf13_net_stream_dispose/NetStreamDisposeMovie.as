/* Copyright (c) 2026 bhgv
 * EN: Keep or discard the last video frame, then reuse the same stream.
 * RU: Сохранить или удалить последний кадр, затем повторно использовать поток.
 */
package
{
    import flash.display.MovieClip;
    import flash.media.Video;
    import flash.net.NetConnection;
    import flash.net.NetStream;

    public final class NetStreamDisposeMovie extends MovieClip
    {
        private var connection:NetConnection; // Local connection / Локальное соединение.
        private var stream:NetStream; // Retained stream / Удерживаемый поток.
        private var first:Video; // First surface / Первая поверхность.
        private var second:Video; // Second surface / Вторая поверхность.


        // EN: Trace boundaries let the test host publish and inspect real bitmap storage.
        // RU: Метки trace дают тестовому хосту моменты публикации и проверки растра.
        public function NetStreamDisposeMovie()
        {
            super();
            stop();
            connection = new NetConnection();
            connection.connect(null);
            stream = new NetStream(connection);
            var available:Boolean = "dispose" in stream;
            if (stream.hasOwnProperty("dispose") != available || stream.propertyIsEnumerable("dispose"))
            {
                trace("reflection error");
                return;
            }
            if (!available)
            {
                trace("hidden");
                return;
            }
            first = new Video(16, 16);
            second = new Video(16, 16);
            addChild(first);
            addChild(second);
            first.attachNetStream(stream);
            second.attachNetStream(stream);

            stream.play("clip.flv");
            trace("paint");
            stream.close();
            trace("closed");

            var release:Function = stream["dispose"];
            try
            {
                release(1);
            }
            catch (e:ArgumentError)
            {
                trace("arity");
            }
            release();
            trace("disposed");

            stream.play("clip.flv");
            trace("paint");
            stream.dispose();
            trace("disposed");
            stream.dispose();
            trace("disposed");

            stream.play("clip.flv");
            trace("paint");
        }
    }
}
