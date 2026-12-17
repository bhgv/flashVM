/* Copyright (c) 2026 bhgv
 * EN: Verify both remoting encodings, the connection default and typed status properties.
 * RU: Проверить оба формата удалённых вызовов, настройку по умолчанию и состояние соединения.
 */
package demo
{
    import flash.display.MovieClip;
    import flash.net.NetConnection;
    import flash.net.NetStream;
    import flash.net.ObjectEncoding;
    import flash.net.Responder;
    import flash.net.SharedObject;

    public final class Player9RemotingMovie extends MovieClip
    {
        private var connection:NetConnection;
        private var modern:NetConnection;


        /* EN: Send a required header and two typed arguments through the normal owner queue.
         * RU: Передать обязательный заголовок и два типизированных аргумента через штатную очередь. */
        public function Player9RemotingMovie()
        {
            var service:Class = SharedObject;
            try
            {
                new service();
            }
            catch (error:ArgumentError)
            {
                trace("shared factory", error.errorID);
            }
            modern = new NetConnection();
            NetConnection.defaultObjectEncoding = ObjectEncoding.AMF0;
            connection = new NetConnection();
            trace("rpc modes", modern.objectEncoding, connection.objectEncoding,
                NetConnection.defaultObjectEncoding);
            modern.objectEncoding = ObjectEncoding.AMF0;
            modern.objectEncoding = ObjectEncoding.AMF3;
            NetConnection.defaultObjectEncoding = ObjectEncoding.AMF3;
            trace("rpc copies", connection.objectEncoding, modern.objectEncoding, modern.client === modern);
            var client:Object = {ready: true};
            modern.client = client;
            trace("rpc client", modern.client === client, modern.proxyType);
            modern.proxyType = "CONNECT";
            trace("rpc proxy", modern.proxyType);
            localOptions();
            connection.connect("http://gateway.test/echo");
            connection.addHeader("fixture", true, "tag");
            connection.call("echo", new Responder(replied, unexpected), 7, "ask");
            trace("rpc queued", connection.uri);
        }


        /* EN: Check the direct transport's metadata and validation before and after close.
         * RU: Проверить метаданные прямого транспорта и ошибки до и после закрытия. */
        private function localOptions():void
        {
            var local:NetConnection = new NetConnection();
            try
            {
                trace(local.usingTLS);
            }
            catch (error:ArgumentError)
            {
                trace("rpc idle TLS");
            }
            local.connect(null);
            var stream:NetStream = new NetStream(local);
            trace("rpc direct", local.connectedProxyType, local.usingTLS, stream.objectEncoding);
            try
            {
                local.objectEncoding = ObjectEncoding.AMF0;
            }
            catch (error:ReferenceError)
            {
                trace("rpc frozen", local.objectEncoding);
            }
            local.close();
            try
            {
                trace(local.connectedProxyType);
            }
            catch (error:ArgumentError)
            {
                trace("rpc idle proxy");
            }
            try
            {
                trace(stream.objectEncoding);
            }
            catch (error:ArgumentError)
            {
                trace("rpc stream closed");
            }
        }


        /* EN: Decode the typed reply. A subsequent call is invalidated before it can leave the owner.
         * RU: Прочитать типизированный ответ. Следующий вызов отменяется до отправки владельцем. */
        private function replied(value:String):void
        {
            trace("rpc result", value);
            connection.call("obsolete", new Responder(unexpected));
            connection.close();
            trace("rpc closed", connection.uri === null);
            modern.connect("http://gateway.test/amf3");
            modern.addHeader("fixture", true, "tag");
            modern.call("echo", new Responder(repliedModern, unexpected), 7, "ask");
        }


        /* EN: Require an AMF3 reply independently of the earlier AMF0 transaction.
         * RU: Принять ответ AMF3 независимо от предшествующего вызова AMF0. */
        private function repliedModern(value:String):void
        {
            trace("rpc amf3", value);
        }


        /* EN: Reject an error or cancelled reply. / RU: Отклонить ошибочный или отменённый ответ. */
        private function unexpected(value:*):void
        {
            throw new Error("Unexpected remoting reply");
        }
    }
}
