/* Copyright (c) 2026 bhgv
 * EN: Verify Socket bytes and state over an independently encoded loopback exchange.
 * RU: Проверить байты и состояние Socket в локальном обмене с независимым кодированием.
 */
package demo
{
    import flash.display.MovieClip;
    import flash.errors.EOFError;
    import flash.errors.IOError;
    import flash.events.Event;
    import flash.events.ProgressEvent;
    import flash.events.SecurityErrorEvent;
    import flash.net.Socket;
    import flash.utils.ByteArray;
    import flash.utils.Endian;
    import flash.utils.IDataInput;
    import flash.utils.IDataOutput;

    public class Player9SocketMovie extends MovieClip
    {
        private var socket:Socket = new Socket();
        private var sessions:int;
        private var prefix:Boolean;

        /* EN: Confirm disconnected defaults and start the host-approved attempt.
         * RU: Проверить начальное состояние и начать одобренное хостом подключение. */
        public function Player9SocketMovie()
        {
            trace("socket-idle|" + socket.connected + "|" + socket.bytesAvailable + "|" +
                socket.endian + "|" + socket.objectEncoding + "|" + closedErrors());
            socket.addEventListener(Event.CONNECT, connected);
            socket.addEventListener(Event.CLOSE, closed);
            socket.addEventListener(ProgressEvent.SOCKET_DATA, data);
            socket.addEventListener(SecurityErrorEvent.SECURITY_ERROR, denied);
            socket.connect("127.0.0.1", CONFIG::socketPort);
        }

        /* EN: Identify disconnected I/O errors without changing the Socket state.
         * RU: Проверить ошибки ввода-вывода без изменения состояния Socket. */
        private function closedErrors():String
        {
            var read:int;
            var write:int;
            var close:int;
            try
            {
                socket.readByte();
            }
            catch (e:IOError)
            {
                read = e.errorID;
            }
            try
            {
                socket.flush();
            }
            catch (e:IOError)
            {
                write = e.errorID;
            }
            try
            {
                socket.close();
            }
            catch (e:IOError)
            {
                close = e.errorID;
            }
            return read + "|" + write + "|" + close;
        }

        /* EN: Send signed, unsigned, counted text, copied bytes and both AMF encodings.
         * RU: Отправить числа, текст с длиной, срез байтов и данные в обеих кодировках AMF. */
        private function connected(event:Event):void
        {
            ++sessions;
            prefix = false;
            var output:IDataOutput = socket;
            socket.endian = Endian.LITTLE_ENDIAN;
            socket.objectEncoding = 3;
            trace("socket-connect|" + (event.target === socket) + "|" + socket.connected + "|" +
                socket.endian + "|" + socket.bytesAvailable);
            output.writeBoolean(true);
            output.writeByte(-7);
            output.writeShort(0x1234);
            output.writeInt(-7654321);
            output.writeUnsignedInt(0xfedcba98);
            output.writeFloat(1.5);
            output.writeDouble(-9.25);
            output.writeUTF("Hi");
            output.writeUTFBytes("N\x00");
            output.writeMultiByte("Яя", "windows-1251");
            var source:ByteArray = new ByteArray();
            source.writeUTFBytes("WXYZ");
            output.writeBytes(source, 1, 2);
            output.writeObject(37);
            socket.objectEncoding = 0;
            output.writeObject(true);
            socket.flush();
        }

        /* EN: Retain the single-byte prefix on EOF, then decode the entire response.
         * RU: Сохранить первый байт при EOF, затем разобрать полный ответ. */
        private function data(event:ProgressEvent):void
        {
            var input:IDataInput = socket;
            if (!prefix)
            {
                var eof:int;
                try
                {
                    input.readUnsignedInt();
                }
                catch (e:EOFError)
                {
                    eof = e.errorID;
                }
                trace("socket-prefix|" + (event.target === socket) + "|" + input.bytesAvailable + "|" + eof);
                prefix = true;
                socket.writeByte(0x70);
                socket.flush();
                return;
            }
            if (input.bytesAvailable < 49)
            {
                return;
            }
            trace("socket-numbers|" + input.readBoolean() + "|" + input.readByte() + "|" +
                input.readUnsignedByte() + "|" + input.readShort() + "|" + input.readUnsignedShort() + "|" +
                input.readInt() + "|" + input.readUnsignedInt().toString(16) + "|" +
                input.readFloat() + "|" + input.readDouble());
            var utf:String = input.readUTF();
            var raw:String = input.readUTFBytes(2);
            var legacy:String = input.readMultiByte(2, "cp1251");
            var target:ByteArray = new ByteArray();
            target.writeByte(0x55);
            input.readBytes(target, 1, 3);
            target.position = 0;
            trace("socket-data|" + utf + "|" + raw.length + "|" + raw.charCodeAt(0) + "|" + legacy + "|" +
                target.readUnsignedByte() + "|" + target.readUnsignedByte() + "|" +
                target.readUnsignedByte() + "|" + target.readUnsignedByte());
            socket.objectEncoding = 3;
            var first:* = input.readObject();
            socket.objectEncoding = 0;
            trace("socket-amf|" + first + "|" + input.readObject() + "|" + socket.objectEncoding +
                "|" + socket.bytesAvailable);
            if (sessions === 1)
            {
                socket.close();
                trace("socket-local-close|" + socket.connected + "|" + socket.bytesAvailable + "|" + closedErrors());
                socket.connect("127.0.0.1", CONFIG::socketPort);
            }
            else
            {
                socket.writeByte(0x71);
                socket.flush();
            }
        }

        /* EN: Report only the explicit peer shutdown from the second session.
         * RU: Сообщить о закрытии второй стороной только во второй сессии. */
        private function closed(event:Event):void
        {
            trace("socket-close|" + (event.target === socket) + "|" + socket.connected);
        }

        /* EN: Verify the rejected host policy leaves the Socket closed.
         * RU: Проверить, что запрет политикой хоста оставляет Socket закрытым. */
        private function denied(event:SecurityErrorEvent):void
        {
            trace("socket-denied|" + (event.target === socket) + "|" + socket.connected);
        }
    }
}
