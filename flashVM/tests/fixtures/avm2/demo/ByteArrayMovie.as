// Copyright (c) 2026 bhgv
// EN: Exercise binary I/O and zlib through normal Flex-generated SWF 9 bytecode.
// RU: Проверить двоичный ввод-вывод и zlib через обычный байткод SWF 9 из Flex.
package demo
{
    import flash.display.MovieClip;
    import flash.errors.EOFError;
    import flash.errors.IOError;
    import flash.utils.ByteArray;
    import flash.utils.Endian;
    import flash.utils.IDataInput;
    import flash.utils.IDataOutput;

    public class ByteArrayMovie extends MovieClip
    {
        // EN: Exercise independent behaviors in a fixed trace order.
        // RU: Проверить независимые возможности в заданном порядке вывода.
        public function ByteArrayMovie()
        {
            numbers();
            ranges();
            strings();
            multibyte();
            packing();
            failures();
        }

        // EN: Verify exact Latin-1 and UTF-8 bytes and explicit-length reads through both interfaces.
        // RU: Сверить точные байты Latin-1 и UTF-8 и чтение по заданной длине через оба интерфейса.
        private function multibyte():void
        {
            var bytes:ByteArray = new ByteArray();
            var write:IDataOutput = bytes;
            var read:IDataInput = bytes;
            write.writeMultiByte("é", "iso-8859-1");
            bytes.writeMultiByte("Я🙂", "UTF-8");
            var exact:Boolean = bytes.length === 7 && bytes[0] === 233 && bytes[1] === 208 &&
                bytes[2] === 175 && bytes[3] === 240 && bytes[4] === 159 && bytes[5] === 153 && bytes[6] === 130;
            bytes.position = 0;
            trace("multibyte", exact, read.readMultiByte(1, "iso-8859-1") === "é",
                bytes.readMultiByte(6, "UTF-8") === "Я🙂", bytes.bytesAvailable);
        }

        // EN: Check both byte orders, signedness and IEEE-754 fields.
        // RU: Проверить оба порядка байтов, знаковость и поля IEEE 754.
        private function numbers():void
        {
            var bytes:ByteArray = new ByteArray();
            var write:IDataOutput = bytes;
            var read:IDataInput = bytes;
            trace("type", bytes is ByteArray, bytes is IDataInput, bytes is IDataOutput,
                ByteArray(read) === bytes, ({} as ByteArray) === null, bytes.endian);
            write.writeBoolean(true);
            bytes.writeBoolean(false);
            bytes.writeByte(-2);
            bytes.writeByte(-1);
            bytes.writeShort(-32767);
            bytes.writeShort(65534);
            bytes.writeInt(-2147483647);
            bytes.writeUnsignedInt(4294967294);
            bytes.position = 0;
            trace("big", bytes[4], bytes[5], read.readBoolean(), read.readBoolean(), bytes.readByte(),
                bytes.readUnsignedByte(), bytes.readShort(), bytes.readUnsignedShort(), bytes.readInt(),
                bytes.readUnsignedInt(), bytes.bytesAvailable);
            var endianKey:String = "LITTLE_ENDIAN";
            bytes.endian = Object(Endian)[endianKey];
            bytes.writeInt(16909060);
            bytes.writeFloat(1.25);
            bytes.writeDouble(-0.0);
            bytes.writeFloat(Number.NaN);
            bytes.position = 16;
            var method:Function = bytes.readInt;
            var integer:int = method();
            var fraction:Number = bytes.readFloat();
            var zero:Number = bytes.readDouble();
            var nan:Number = bytes.readFloat();
            trace("little", bytes[16], bytes[19], integer, fraction,
                1 / zero === Number.NEGATIVE_INFINITY, nan != nan, bytes.position);
        }

        // EN: Copy ranges both ways, including overlap and sparse writes.
        // RU: Копировать диапазоны в обе стороны, включая перекрытие и разреженную запись.
        private function ranges():void
        {
            var bytes:ByteArray = new ByteArray();
            bytes[3] = 260;
            bytes[1] = -1;
            var target:ByteArray = new ByteArray();
            target.position = 2;
            target.writeBytes(bytes, 1, 0);
            bytes.position = 1;
            bytes.readBytes(target, 6, 2);
            trace("range", bytes.length, bytes.position, target.position, target.length,
                target[0], target[2], target[4], target[5], target[6], target[7],
                target[8] === undefined, "3" in target, "8" in target);
            target.length = 3;
            bytes.position = 2;
            bytes.writeBytes(bytes, 0, 3);
            bytes.position = 1;
            bytes.readBytes(bytes, 0, 3);
            trace("overlap", target.position, bytes.position, bytes.length,
                bytes[0], bytes[1], bytes[2], bytes[3], bytes[4]);
            bytes.position = 10;
            bytes.writeByte(171);
            bytes.length = 6;
            bytes.length = 11;
            trace("sparse", bytes.position, bytes.length, bytes[6], bytes[10]);
        }

        // EN: Verify encoded byte lengths, UTF-8 BOM, NUL and UTF-16 BOM.
        // RU: Проверить байтовые длины, BOM UTF-8 и UTF-16 и нулевой байт.
        private function strings():void
        {
            var bytes:ByteArray = new ByteArray();
            bytes.endian = Endian.LITTLE_ENDIAN;
            bytes.writeUTF("Я🙂");
            bytes.writeUTFBytes("\ufeffa\u0000b");
            bytes.writeByte(90);
            bytes.position = 0;
            var prefix:uint = bytes.readUnsignedShort();
            bytes.position = 0;
            trace("utf", prefix, bytes.readUTF() == "Я🙂", bytes.readUTFBytes(6), bytes.readUnsignedByte(), bytes.bytesAvailable);
            bytes = new ByteArray();
            bytes.writeShort(0xfffe);
            bytes.endian = Endian.LITTLE_ENDIAN;
            bytes.writeShort(1041);
            bytes.writeShort(0xd83d);
            bytes.writeShort(0xde42);
            bytes.position = 3;
            trace("bom", String(bytes) == "Б🙂", bytes.toString().length, bytes.position);
            bytes.length = 0;
            bytes.writeUTFBytes("Я🙂");
            trace("text", bytes.toString() == "Я🙂", bytes.position);
            bytes.length = 0;
            bytes.writeUTF(String.fromCharCode(0xd800));
            bytes.writeByte(255);
            bytes.position = 0;
            trace("utf-invalid", bytes.readUTF().charCodeAt(0), bytes.readUTFBytes(1).charCodeAt(0));
        }

        // EN: Check a known zlib stream, then compress a payload spanning several chunks.
        // RU: Проверить известный поток zlib, затем сжать данные из нескольких блоков.
        private function packing():void
        {
            var known:Array = [120, 156, 203, 72, 205, 201, 201, 7, 0, 6, 44, 2, 21];
            var bytes:ByteArray = new ByteArray();
            for (var k:uint = 0; k < known.length; ++k)
            {
                bytes.writeByte(known[k]);
            }
            bytes.position = 2;
            bytes.uncompress();
            trace("known", bytes.position, bytes.readUTFBytes(bytes.length));
            bytes.length = 0;
            for (var i:uint = 0; i < 5000; ++i)
            {
                bytes.writeUnsignedInt(i);
            }
            bytes.position = 7;
            bytes.compress();
            trace("compressed", bytes.position == bytes.length, bytes.length < 20000, bytes[0]);
            bytes.uncompress();
            trace("expanded", bytes.position, bytes.length, bytes.readUnsignedInt());
            bytes.position = 19996;
            trace("tail", bytes.readUnsignedInt(), bytes.bytesAvailable);
        }

        // EN: Catch bounds, truncated data, and invalid property and enum values.
        // RU: Перехватить ошибки границ, обрезанных данных, свойств и перечисления.
        private function failures():void
        {
            var bytes:ByteArray = new ByteArray();
            bytes.writeByte(65);
            bytes.position = 0;
            try { bytes.readInt(); }
            catch (eof:EOFError) { trace("eof", eof.errorID, bytes.position, eof is IOError); }
            bytes.position = 0;
            try { bytes.uncompress(); }
            catch (io:IOError) { trace("zlib-error", io.errorID, bytes.position, bytes[0]); }
            try { bytes.writeBytes(bytes, 0, 2); }
            catch (range:RangeError) { trace("range-error", range.errorID, bytes.position, bytes.length); }
            try { bytes.endian = "invalid"; }
            catch (option:ArgumentError) { trace("endian-error", option.errorID, bytes.endian); }
            var key:String = "bytesAvailable";
            try { Object(bytes)[key] = 8; }
            catch (readOnly:ReferenceError) { trace("readonly", readOnly.errorID); }
            try { Object(Endian)["BIG_ENDIAN"] = "invalid"; }
            catch (constant:ReferenceError) { trace("constant", constant.errorID, Endian.BIG_ENDIAN); }
            try { ByteArray({}); }
            catch (cast:TypeError) { trace("cast", cast.errorID); }
            bytes.length = 0;
            bytes.writeShort(9);
            bytes.position = 0;
            try { bytes.readUTF(); }
            catch (textEOF:EOFError) { trace("utf-eof", textEOF.errorID, bytes.position); }
        }
    }
}
