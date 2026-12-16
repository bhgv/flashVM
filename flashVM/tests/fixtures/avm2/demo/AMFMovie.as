// Copyright (c) 2026 bhgv
// EN: Check AMF wire bytes and restored data graphs using Flex SWF 9 bytecode.
// RU: Проверить байты AMF и восстановленные графы данных через байткод SWF 9 из Flex.
package demo
{
    import flash.display.MovieClip;
    import flash.errors.EOFError;
    import flash.net.ObjectEncoding;
    import flash.utils.ByteArray;
    import flash.utils.Endian;
    import flash.utils.IDataInput;
    import flash.utils.IDataOutput;

    public class AMFMovie extends MovieClip
    {
        // EN: Run independent default, wire, graph and failure cases in trace order.
        // RU: Запустить независимые проверки настроек, формата, графов и ошибок.
        public function AMFMovie()
        {
            defaults();
            integers();
            graph();
            traits();
            legacy();
            invalid();
        }

        // EN: Verify that the class default only affects subsequently created buffers.
        // RU: Проверить, что значение класса влияет только на новые буферы.
        private function defaults():void
        {
            var a:ByteArray = new ByteArray();
            var property:String = "defaultObjectEncoding";
            Object(ByteArray)[property] = ObjectEncoding.AMF0;
            var b:ByteArray = new ByteArray();
            var data:IDataOutput = b;
            trace("default", ObjectEncoding.DEFAULT, ObjectEncoding.AMF3, a.objectEncoding,
                b.objectEncoding, Object(ByteArray)[property], data.objectEncoding);
            data.objectEncoding = ObjectEncoding.AMF3;
            ByteArray.defaultObjectEncoding = ObjectEncoding.AMF3;
            trace("encoding", b.objectEncoding, ByteArray.defaultObjectEncoding);
        }

        // EN: Return the buffer contents as auditable decimal byte values.
        // RU: Вернуть содержимое буфера в виде десятичных значений байтов для сверки.
        private function wire(bytes:ByteArray):String
        {
            var result:Array = [];
            for (var i:uint = 0; i < bytes.length; ++i)
            {
                result.push(bytes[i]);
            }
            return result.join(",");
        }

        // EN: Fill a buffer from independently authored reference bytes.
        // RU: Заполнить буфер независимо заданными байтами эталона.
        private function fixture(sequence:Array, encoding:uint = 3):ByteArray
        {
            var result:ByteArray = new ByteArray();
            result.objectEncoding = encoding;
            for (var i:uint = 0; i < sequence.length; ++i)
            {
                result.writeByte(sequence[i]);
            }
            result.position = 0;
            return result;
        }

        // EN: Cover all four U29 lengths, signed limits, and the IEEE double path.
        // RU: Проверить четыре длины U29, знаковые границы и запись double.
        private function integers():void
        {
            var numbers:Array = [0, 127, 128, 16383, 16384, 2097151, 2097152, -268435456, 268435455];
            var bytes:ByteArray = new ByteArray();
            var output:IDataOutput = bytes;
            var input:IDataInput = bytes;
            output.endian = Endian.LITTLE_ENDIAN;
            trace("amf order", output.endian, input.endian);
            for (var i:uint = 0; i < numbers.length; ++i)
            {
                output.writeObject(numbers[i]);
            }
            trace("u29", wire(bytes));
            var length:uint = bytes.length;
            bytes.writeObject(268435456);
            bytes.writeObject(-0.0);
            bytes.writeObject(Number.NaN);
            bytes.position = 0;
            var ok:Boolean = true;
            for (i = 0; i < numbers.length; ++i)
            {
                ok = input.readObject() === numbers[i] && ok;
            }
            var boundary:Boolean = bytes.position == length;
            var outside:* = bytes.readObject();
            var negativeZero:* = bytes.readObject();
            var nan:* = bytes.readObject();
            trace("numbers", ok, boundary, outside, 1 / Number(negativeZero) === Number.NEGATIVE_INFINITY, nan != nan);
        }

        // EN: Check shared objects, a cycle, sparse/associative fields and binary data.
        // RU: Проверить общие объекты, цикл, разреженные и именованные поля и двоичные данные.
        private function graph():void
        {
            var bytes:ByteArray = new ByteArray();
            var data:ByteArray = new ByteArray();
            data.writeUnsignedInt(16909060);
            var original:Array = [];
            var part:Object = {text:"Я🙂\u0000", parent:original};
            original[4] = part;
            original[0] = part;
            original[1] = data;
            original[2] = original;
            original.extra = data;
            original.length = 12;
            bytes.writeObject(original);
            var firstLength:uint = bytes.position;
            bytes.writeObject(data);
            bytes.position = 0;
            var decoded:Array = bytes.readObject() as Array;
            var binary:ByteArray = decoded[1] as ByteArray;
            var second:Boolean = bytes.position == firstLength;
            var independent:ByteArray = bytes.readObject() as ByteArray;
            var text:String = decoded[0].text;
            trace("graph", decoded.length, !(3 in decoded), !(10 in decoded), decoded[0] === decoded[4],
                decoded[0].parent === decoded, decoded[2] === decoded, decoded.extra === binary, text.length,
                text.charCodeAt(3), binary.position, binary.readUnsignedInt(), binary !== independent, second);
            var exact:ByteArray = new ByteArray();
            exact.writeObject(["Я", "Я"]);
            trace("strings", wire(exact));
            exact.length = 0;
            exact.writeObject([{}, {}]);
            trace("trait-wire", wire(exact));
            var self:ByteArray = new ByteArray();
            self.writeByte(255);
            self.writeObject(self);
            self.position = 1;
            var snapshot:ByteArray = self.readObject() as ByteArray;
            trace("self-buffer", snapshot.length, snapshot[0], self.bytesAvailable);
            var far:Array = [];
            far[1000000] = 17;
            bytes.length = 0;
            bytes.writeObject(far);
            bytes.position = 0;
            far = bytes.readObject() as Array;
            trace("far", bytes.length < 30, far.length, !(0 in far), far[1000000]);
        }

        // EN: Decode a named sealed trait and then its reuse in a different object.
        // RU: Прочитать именованное описание фиксированных полей и его повторное использование.
        private function traits():void
        {
            var bytes:ByteArray = fixture([9, 5, 1, 10, 19, 7, 80, 107, 116, 3, 110, 4, 7, 10, 1, 4, 9]);
            var decoded:Array = bytes.readObject() as Array;
            trace("traits", decoded.length, decoded[0].n, decoded[1].n, decoded[0] !== decoded[1], bytes.bytesAvailable);
        }

        // EN: Check an AMF0 wire oracle and a cyclic graph through the existing codec.
        // RU: Проверить байты AMF0 и циклический граф через существующий кодек.
        private function legacy():void
        {
            var bytes:ByteArray = new ByteArray();
            bytes.objectEncoding = ObjectEncoding.AMF0;
            bytes.endian = Endian.LITTLE_ENDIAN;
            bytes.writeObject(1);
            bytes.writeObject("Я");
            trace("amf0-wire", wire(bytes));
            bytes.position = 0;
            trace("amf0-values", bytes.readObject(), bytes.readObject());
            bytes.length = 0;
            var obj:Object = {text:"abc"};
            var list:Array = [obj, obj];
            obj.loop = list;
            obj[12] = "index";
            list.extra = true;
            bytes.writeObject(list);
            bytes.position = 0;
            var read:Array = bytes.readObject() as Array;
            trace("amf0-graph", read.length, read[0].text, read[0] === read[1], read[0].loop === read, read.extra, read[0][12], 12 in read[0]);
        }

        // EN: Catch EOF and invalid references without consuming input or partially writing.
        // RU: Перехватить конец данных и неверные ссылки без сдвига курсора или частичной записи.
        private function invalid():void
        {
            var bytes:ByteArray = fixture([6, 2]);
            try
            {
                bytes.readObject();
            }
            catch (ref:ArgumentError)
            {
                trace("bad-ref", ref.errorID, bytes.position);
            }
            bytes = fixture([9, 7, 1, 0]);
            try
            {
                bytes.readObject();
            }
            catch (eof:EOFError)
            {
                trace("amf3-eof", eof.errorID, bytes.position);
            }
            bytes = fixture([2, 0, 4, 97], ObjectEncoding.AMF0);
            try
            {
                bytes.readObject();
            }
            catch (legacyEOF:EOFError)
            {
                trace("amf0-eof", legacyEOF.errorID, bytes.position);
            }
            try
            {
                bytes.objectEncoding = 9;
            }
            catch (mode:ArgumentError)
            {
                trace("bad-encoding", mode.errorID, bytes.objectEncoding);
            }
            bytes.position = bytes.length;
            try
            {
                bytes.writeObject({unsupported:new ByteArray()});
            }
            catch (unsupported:ArgumentError)
            {
                trace("amf0-unsupported", unsupported.errorID, bytes.position, bytes.length);
            }
        }
    }
}
