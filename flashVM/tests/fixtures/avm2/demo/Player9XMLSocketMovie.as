/* Copyright (c) 2026 bhgv
 * EN: Verify XMLSocket framing, close and policy events against a local test peer.
 * RU: Сверить кадрирование XMLSocket, закрытие и события политики с локальным участником.
 */
package demo
{
    import flash.display.MovieClip;
    import flash.events.DataEvent;
    import flash.events.Event;
    import flash.events.SecurityErrorEvent;
    import flash.errors.IOError;
    import flash.net.XMLSocket;

    public final class Player9XMLSocketMovie extends MovieClip
    {
        private var socket:XMLSocket = new XMLSocket();
        private var session:int;


        /* EN: Exercise the disconnected contract before requesting a host-authorized connection.
         * RU: Проверить отключённое состояние перед запросом допуска у хоста. */
        public function Player9XMLSocketMovie()
        {
            var failure:int;
            try
            {
                socket.send("before connect");
            }
            catch (error:IOError)
            {
                failure = error.errorID;
            }
            trace("xml-idle", socket.connected, failure);
            socket.addEventListener(Event.CONNECT, connected);
            socket.addEventListener(DataEvent.DATA, data);
            socket.addEventListener(Event.CLOSE, closed);
            socket.addEventListener(SecurityErrorEvent.SECURITY_ERROR, denied);
            socket.connect("127.0.0.1", CONFIG::socketPort);
        }


        /* EN: Send one XML object with a multibyte character.
         * RU: Отправить один объект XML с многобайтовым символом. */
        private function connected(event:Event):void
        {
            trace("xml-connect", ++session, event.target === socket, socket.connected);
            socket.send(<data>é</data>);
        }


        /* EN: Handle two null-delimited messages and close only the first session from the guest.
         * RU: Принять два сообщения с нулевым разделителем и закрыть из сценария только первый сеанс. */
        private function data(event:DataEvent):void
        {
            trace("xml-data", event.data, event.text === event.data, event.target === socket, socket.connected);
            if (event.data === "second")
            {
                if (session == 1)
                {
                    socket.close();
                    trace("xml-local-close", socket.connected);
                    socket.connect("127.0.0.1", CONFIG::socketPort);
                }
                else
                {
                    socket.send("done");
                }
            }
        }


        /* EN: Observe a remote close with the previous connection already cleared.
         * RU: Проверить, что удалённое закрытие приходит после сброса соединения. */
        private function closed(event:Event):void
        {
            trace("xml-closed", event.target === socket, socket.connected);
        }


        /* EN: Distinguish the host's denial from an established attempt.
         * RU: Отличить запрет хоста от установленного соединения. */
        private function denied(event:SecurityErrorEvent):void
        {
            trace("xml-denied", event.target === socket, socket.connected);
        }
    }
}
