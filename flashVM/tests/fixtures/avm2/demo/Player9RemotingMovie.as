/* Copyright (c) 2026 bhgv
 * EN: Verify an AMF0 HTTP envelope and its AS3 Responder on the owner.
 * RU: Сверить конверт AMF0 для HTTP и обработчик Responder в потоке владельца.
 */
package demo
{
    import flash.display.MovieClip;
    import flash.net.NetConnection;
    import flash.net.Responder;

    public final class Player9RemotingMovie extends MovieClip
    {
        private var connection:NetConnection;


        /* EN: Send a required header and two typed arguments through the normal owner queue.
         * RU: Передать обязательный заголовок и два типизированных аргумента через штатную очередь. */
        public function Player9RemotingMovie()
        {
            connection = new NetConnection();
            connection.connect("http://gateway.test/echo");
            connection.addHeader("fixture", true, "tag");
            connection.call("echo", new Responder(replied, unexpected), 7, "ask");
            trace("rpc queued", connection.uri);
        }


        /* EN: Decode the typed reply. A subsequent call is invalidated before it can leave the owner.
         * RU: Прочитать типизированный ответ. Следующий вызов отменяется до отправки владельцем. */
        private function replied(value:String):void
        {
            trace("rpc result", value);
            connection.call("obsolete", new Responder(unexpected));
            connection.close();
            trace("rpc closed", connection.uri === null);
        }


        /* EN: Reject an error or cancelled reply. / RU: Отклонить ошибочный или отменённый ответ. */
        private function unexpected(value:*):void
        {
            throw new Error("Unexpected remoting reply");
        }
    }
}
