// Copyright (c) 2026 bhgv
// EN: Exercise binary Socket I/O, typed interfaces and owner-thread events.
// RU: Проверить двоичный Socket, типизированные интерфейсы и события владельца.
package demo
{
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.events.ProgressEvent;
    import flash.events.SecurityErrorEvent;
    import flash.net.Socket;
    import flash.utils.Endian;
    import flash.utils.IDataInput;
    import flash.utils.IDataOutput;

    public class Player9SocketMovie extends MovieClip
    {
        private var socket:Socket;

        // EN: Connect to the loopback fixture port. / RU: Подключиться к порту локальной проверки.
        public function Player9SocketMovie()
        {
            socket = new Socket();
            socket.addEventListener(Event.CONNECT, connected);
            socket.addEventListener(Event.CLOSE, closed);
            socket.addEventListener(ProgressEvent.SOCKET_DATA, data);
            socket.addEventListener(SecurityErrorEvent.SECURITY_ERROR, denied);
            socket.connect("127.0.0.1", CONFIG::socketPort);
        }

        // EN: Flush a binary request including NUL. / RU: Отправить двоичный запрос с нулевым байтом.
        private function connected(event:Event):void
        {
            var output:IDataOutput = socket;
            output.endian = Endian.LITTLE_ENDIAN;
            output.writeShort(0x1234);
            output.writeByte(0);
            output.writeMultiByte("Яя", "windows-1251");
            trace("socket-connect|" + (event.target === socket) + "|" + socket.connected);
            socket.flush();
        }

        // EN: Decode the fragmented response when all four bytes have arrived.
        // RU: Разобрать ответ после получения всех четырёх байтов.
        private function data(event:ProgressEvent):void
        {
            var input:IDataInput = socket;
            if (input.bytesAvailable >= 4)
            {
                trace("socket-data|" + (event.target === socket) + "|" + input.readUnsignedShort() +
                    "|" + input.readMultiByte(2, "cp1251") + "|" + input.bytesAvailable + "|" + event.bytesTotal);
            }
        }

        // EN: Report the peer shutdown. / RU: Сообщить о закрытии второй стороной.
        private function closed(event:Event):void
        {
            trace("socket-close|" + socket.connected);
        }

        // EN: Verify a host policy veto. / RU: Проверить запрет политикой хоста.
        private function denied(event:SecurityErrorEvent):void
        {
            trace("socket-denied|" + (event.target === socket) + "|" + socket.connected);
        }
    }
}
