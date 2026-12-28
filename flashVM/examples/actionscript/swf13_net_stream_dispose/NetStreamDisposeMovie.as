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
            this.stop();
            var connection:NetConnection = new NetConnection();
            this.connection = connection;
            connection.connect(null);
            var stream:NetStream = new NetStream(connection);
            this.stream = stream;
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
            var first:Video = new Video(16, 16);
            this.first = first;
            var second:Video = new Video(16, 16);
            this.second = second;
            this.addChild(first);
            this.addChild(second);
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
