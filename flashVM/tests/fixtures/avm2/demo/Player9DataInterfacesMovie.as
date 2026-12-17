/* Copyright (c) 2026 bhgv
 * EN: Verify typed ByteArray input and output against an independent byte sequence.
 * RU: Проверить типизированный ввод и вывод ByteArray с независимым набором байтов.
 */
package demo
{
    import flash.display.MovieClip;
    import flash.errors.EOFError;
    import flash.utils.ByteArray;
    import flash.utils.Endian;
    import flash.utils.IDataInput;
    import flash.utils.IDataOutput;

    public class Player9DataInterfacesMovie extends MovieClip
    {
        /* EN/RU: Check two interface views of one managed buffer. / Проверить два интерфейса одного буфера. */
        public function Player9DataInterfacesMovie()
        {
            var bytes:ByteArray = new ByteArray();
            var writer:IDataOutput = bytes;
            var reader:IDataInput = bytes;
            writer.endian = Endian.LITTLE_ENDIAN;
            writer.objectEncoding = 0;
            write(writer);

            var hex:Array = [];
            bytes.position = 0;
            while (bytes.bytesAvailable)
            {
                var byte:uint = bytes.readUnsignedByte();
                hex.push((byte < 16 ? "0" : "") + byte.toString(16));
            }
            trace("wire", hex.join(""));

            bytes.position = 0;
            reader.endian = Endian.LITTLE_ENDIAN;
            reader.objectEncoding = 0;
            trace("properties", reader.endian, reader.objectEncoding, writer.endian, writer.objectEncoding,
                reader.bytesAvailable);
            read(reader);
            var error:int;
            try
            {
                reader.readShort();
            }
            catch (e:EOFError)
            {
                error = e.errorID;
            }
            trace("eof", error, bytes.position, reader.bytesAvailable);
        }

        /* EN/RU: Encode persistent little-endian fields and a network-order tail. / Записать поля и сетевой порядок. */
        private function write(out:IDataOutput):void
        {
            out.writeBoolean(true);
            out.writeByte(-7);
            out.writeByte(0x81);
            out.writeShort(-259);
            out.writeShort(0xfedc);
            out.writeInt(-1234567);
            out.writeUnsignedInt(0x89abcdef);
            out.writeFloat(-1.5);
            out.writeDouble(3.25);
            out.writeUTF("\u00e9");
            out.writeUTFBytes("A\x00Z");
            out.writeMultiByte("\u042f\u044f", "windows-1251");
            var source:ByteArray = new ByteArray();
            source.writeUTFBytes("WXYZ");
            out.writeBytes(source, 1, 2);
            out.endian = Endian.BIG_ENDIAN;
            out.writeShort(0x1234);
            out.writeObject(true);
        }

        /* EN/RU: Decode exact signed values, text, nonzero copy offset and AMF. / Прочитать числа, текст, срез и AMF. */
        private function read(input:IDataInput):void
        {
            trace("numbers", input.readBoolean(), input.readByte(), input.readUnsignedByte(),
                input.readShort(), input.readUnsignedShort(), input.readInt(),
                input.readUnsignedInt().toString(16), input.readFloat(), input.readDouble());
            var text:String = input.readUTF();
            var raw:String = input.readUTFBytes(3);
            var legacy:String = input.readMultiByte(2, "cp1251");
            var dest:ByteArray = new ByteArray();
            dest.writeByte(0x55);
            input.readBytes(dest, 1, 2);
            dest.position = 0;
            trace("strings", text.charCodeAt(0), raw.length, raw.charCodeAt(0),
                legacy.charCodeAt(0), legacy.charCodeAt(1), dest.length,
                dest.readUnsignedByte(), dest.readUnsignedByte(), dest.readUnsignedByte());
            input.endian = Endian.BIG_ENDIAN;
            trace("tail", input.readUnsignedShort(), input.readObject(), input.bytesAvailable);
        }
    }
}
