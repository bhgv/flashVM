// Copyright (c) 2026 bhgv
// EN: Build a PBJ program in memory; inspect and edit its descriptors.
// RU: Сформировать PBJ в памяти; прочитать и изменить его описания.
package
{
    import flash.display.MovieClip;
    import flash.display.Shader;
    import flash.display.ShaderData;
    import flash.display.ShaderParameter;
    import flash.display.ShaderInput;
    import flash.display.ShaderParameterType;
    import flash.display.ShaderPrecision;
    import flash.errors.EOFError;
    import flash.utils.ByteArray;
    import flash.utils.Endian;
    import flash.utils.getQualifiedClassName;


    public final class ShaderDataMovie extends MovieClip
    {
        public function ShaderDataMovie()
        {
            super();
            var bytes:ByteArray = program();
            bytes.position = 7;
            var shader:Shader = new Shader(bytes);
            var data:ShaderData = shader.data;
            var gain:ShaderParameter = data.gain;
            var bounds:ShaderParameter = data.bounds;
            var image:ShaderInput = data.image;
            trace("header", data.name, data.version, bytes.position,
                shader.precisionHint, getQualifiedClassName(data));
            trace("gain", gain.name, gain.index, gain.type, gain.value[0], gain.label);
            trace("bounds", bounds.index, bounds.type, bounds.value[0], bounds.value[1],
                bounds.value.length, bounds.value === bounds.defaultValue);
            trace("image", image.name, image.index, image.channels, image.width,
                image.height, image.input === null);
            trace("types", data is ShaderData, gain is ShaderParameter, image is ShaderInput,
                ShaderParameterType.FLOAT2, ShaderParameterType.MATRIX4X4,
                ShaderParameterType.BOOL3, ShaderPrecision.FAST);

            // EN: Parameters are indexed separately from textures; internal
            // coordinates and result registers do not become public fields.
            // RU: Индексы параметров и текстур раздельны; координаты и выход
            // не становятся общедоступными полями.
            trace("hidden", "_OutCoord" in data, "result" in data,
                data.missing === undefined);
            var names:int = 0;
            for (var key:String in data)
            {
                if (key == "name" || key == "version" || key == "gain" ||
                    key == "bounds" || key == "image")
                {
                    names++;
                }
            }
            trace("enumeration", names, "gain" in data, data.hasOwnProperty("gain"),
                gain.hasOwnProperty("value"), gain.propertyIsEnumerable("value"));
            data.extra = "local";
            trace("dynamic", data.extra, delete data.extra, data.extra === undefined);
            gain.value = [3];
            image.width = 12;
            image.height = 5;
            image.input = {label:"pixels"};
            shader.precisionHint = ShaderPrecision.FAST;
            trace("edit", gain.value[0], gain.defaultValue[0], image.width,
                image.height, image.input.label, shader.precisionHint);
            try
            {
                Object(gain)["index"] = 99;
            }
            catch (e:Error)
            {
                trace("readonly", gain.index);
            }

            // EN: Replacing with an invalid program must preserve old data.
            // RU: Замена повреждённой программой должна сохранять прежние данные.
            bytes.length = 1;
            try
            {
                shader.byteCode = bytes;
            }
            catch (bad:Error)
            {
                trace("invalid", shader.data === data, bad.errorID, bad is EOFError);
            }
            shader.byteCode = program();
            trace("replace", shader.data !== data, shader.data.gain.value[0],
                data.gain.value[0]);
            shader.data = data;
            trace("assigned", shader.data === data);

            var broken:ByteArray = new ByteArray();
            probe(broken, "empty");
            broken.writeByte(0);
            probe(broken, "nop eof");
            broken[0] = 0xa4;
            probe(broken, "name eof");
            broken[0] = 0xa5;
            probe(broken, "version eof");
            broken[0] = 0xff;
            probe(broken, "unknown");
        }


        // EN: A missing record payload is different from an invalid program.
        // RU: Отсутствие данных записи отличается от некорректной программы.
        private function probe(bytes:ByteArray, label:String):void
        {
            try
            {
                new ShaderData(bytes);
                trace("unexpected", label);
            }
            catch (e:Error)
            {
                trace(label, e.errorID, e is EOFError, e is ArgumentError);
            }
        }


        // EN: Write a zero-terminated UTF-8 name; all source names are ASCII.
        // RU: Записать имя UTF-8 с NUL; все исходные имена ASCII.
        private function wireName(bytes:ByteArray, value:String):void
        {
            bytes.writeUTFBytes(value);
            bytes.writeByte(0);
        }


        // EN: Register declaration (qualifier, type, little-endian index, mask).
        // RU: Объявление регистра (квалификатор, тип, LE-индекс, маска).
        private function parameter(bytes:ByteArray, q:int, type:int,
                                   registerIndex:int, mask:int, label:String):void
        {
            bytes.endian = Endian.LITTLE_ENDIAN;
            bytes.writeByte(0xa1);
            bytes.writeByte(q);
            bytes.writeByte(type);
            bytes.writeShort(registerIndex);
            bytes.writeByte(mask);
            wireName(bytes, label);
        }


        // EN: Metadata arrays carry big-endian float words.
        // RU: Массивы метаданных содержат BE float-слова.
        private function floats(bytes:ByteArray, type:int, label:String,
                                first:Number, second:Number = 0):void
        {
            bytes.writeByte(0xa2);
            bytes.writeByte(type);
            wireName(bytes, label);
            bytes.endian = Endian.BIG_ENDIAN;
            bytes.writeFloat(first);
            if (type == 2)
            {
                bytes.writeFloat(second);
            }
        }


        // EN: Build the program from typed records, never an embedded binary.
        // RU: Собрать программу из типизированных записей, без встроенного бинаря.
        private function program():ByteArray
        {
            var bytes:ByteArray = new ByteArray();
            bytes.endian = Endian.LITTLE_ENDIAN;
            bytes.writeByte(0xa5);
            bytes.writeInt(1);
            bytes.writeByte(0xa4);
            bytes.writeShort(6);
            bytes.writeUTFBytes("sample");
            bytes.writeByte(0xa0);
            bytes.writeByte(8);
            wireName(bytes, "version");
            bytes.writeShort(1);
            parameter(bytes, 1, 2, 0, 12, "_OutCoord");
            parameter(bytes, 1, 1, 3, 8, "gain");
            floats(bytes, 1, "defaultValue", 2);
            bytes.writeByte(0xa2);
            bytes.writeByte(12);
            wireName(bytes, "label");
            wireName(bytes, "Gain");
            parameter(bytes, 1, 2, 9, 3, "bounds");
            floats(bytes, 2, "defaultValue", 4, 8);
            bytes.writeByte(0xa3);
            bytes.writeByte(7);
            bytes.writeByte(4);
            wireName(bytes, "image");
            parameter(bytes, 2, 4, 1, 15, "result");
            return bytes;
        }
    }
}
