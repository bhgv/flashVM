/* Copyright (c) 2026 bhgv
 * EN: Observe NetStream policy snapshots and real pixel reads through a parent display object.
 * RU: Сверять сохранённую политику NetStream и чтение пикселей через родителя Video.
 */
package demo
{
    import flash.display.BitmapData;
    import flash.display.Sprite;
    import flash.events.Event;
    import flash.media.Video;
    import flash.net.NetConnection;
    import flash.net.NetStream;

    [SWF(width="4", height="4", frameRate="24")]
    public final class Player9VideoPolicyMovie extends Sprite
    {
        private var stream:NetStream; /* EN/RU: Own the progressive source. / Источник порционной загрузки. */
        private var view:Video; /* EN/RU: Attach decoded frames. / Показывает декодированные кадры. */
        private var holder:Sprite; /* EN/RU: Exercise deep painting. / Проверка рисования поддерева. */


        /* EN: Set the policy from trusted fixture parameters and toggle it after the request.
         * RU: Установить политику из параметров теста и сменить её после запроса. */
        public function Player9VideoPolicyMovie()
        {
            var connection:NetConnection = new NetConnection();
            connection.connect(null);
            stream = new NetStream(connection);
            trace("default", stream.checkPolicyFile);
            var policy:Boolean = loaderInfo.parameters.policy == "yes";
            stream.checkPolicyFile = policy;
            trace("queued", stream.checkPolicyFile);
            view = new Video(4, 4);
            holder = new Sprite();
            holder.addChild(view);
            addChild(holder);
            view.attachNetStream(stream);
            stream.play("fixture.flv");
            stream.checkPolicyFile = !policy;
            addEventListener(Event.ENTER_FRAME, readFrame);
        }


        /* EN: Draw the nested Video into a fresh bitmap or verify denial before pixels change.
         * RU: Нарисовать вложенный Video в новый растр либо сверить отказ до изменения пикселей. */
        private function tryRead(label:String):void
        {
            var output:BitmapData = new BitmapData(4, 4, false, 0x112233);
            try
            {
                output.draw(holder);
                trace(label, output.getPixel(1, 1).toString(16));
            }
            catch (denied:SecurityError)
            {
                trace(label, "denied", denied.errorID, output.getPixel(1, 1).toString(16));
            }
        }


        /* EN: Read a decoded picture and then try the old surface after the ticket is retired.
         * RU: Прочитать декодированный кадр и проверить старую поверхность после закрытия запроса. */
        private function readFrame(event:Event):void
        {
            if (!stream.bytesTotal || !view.videoWidth)
            {
                return;
            }
            removeEventListener(Event.ENTER_FRAME, readFrame);
            trace("current", stream.checkPolicyFile);
            tryRead("picture");
            stream.close();
            tryRead("stale");
            view.attachNetStream(null);
        }
    }
}
