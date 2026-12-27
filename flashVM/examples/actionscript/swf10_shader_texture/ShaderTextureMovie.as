// Copyright (c) 2026 bhgv
// EN: Source-built PBJ samples BitmapData, ByteArray and Vector textures.
// RU: PBJ из исходника выбирает текстуры BitmapData, ByteArray и Vector.
package
{
    import flash.display.BitmapData;
    import flash.display.MovieClip;
    import flash.display.Shader;
    import flash.display.ShaderInput;
    import flash.display.ShaderJob;
    import flash.utils.ByteArray;
    import flash.utils.Endian;


    public final class ShaderTextureMovie extends MovieClip
    {
        public function ShaderTextureMovie()
        {
            super();
            var colors:BitmapData = new BitmapData(2, 2, false, 0);
            colors.setPixel32(0, 0, 0xffff0000);
            colors.setPixel32(1, 0, 0xff00ff00);
            colors.setPixel32(0, 1, 0xff0000ff);
            colors.setPixel32(1, 1, 0xffffffff);
            var shader:Shader = new Shader(program(4, false, true));
            var image:ShaderInput = shader.data.image;
            image.input = colors;

            // EN: In-place transpose requires a stable source during execution.
            // RU: Транспонирование на месте требует сохранного источника.
            var job:ShaderJob = new ShaderJob(shader, colors);
            job.start(true);
            trace("bitmap", colors.getPixel32(0, 0).toString(16),
                colors.getPixel32(1, 0).toString(16),
                colors.getPixel32(0, 1).toString(16),
                colors.getPixel32(1, 1).toString(16));

            shader = new Shader(program(2, false, false));
            image = shader.data.image;
            image.width = 2;
            image.height = 1;
            var input:ByteArray = new ByteArray();
            input.endian = Endian.LITTLE_ENDIAN;
            input.writeFloat(2);
            input.writeFloat(4);
            input.writeFloat(6);
            input.writeFloat(8);
            input.position = 2;
            image.input = input;
            var result:Vector.<Number> = new Vector.<Number>();
            job = new ShaderJob(shader, result, 3, 1);
            job.start(true);
            trace("bytes", result.length, result[0], result[1], result[2],
                result[3], result[4], result[5], input.position);

            // EN: Linear input, same managed Vector used as input and target.
            // RU: Линейный вход, один управляемый Vector как источник и цель.
            shader = new Shader(program(2, true, false));
            image = shader.data.image;
            image.width = 2;
            image.height = 1;
            var shared:Vector.<Number> = new Vector.<Number>(4);
            shared[0] = 10;
            shared[1] = 20;
            shared[2] = 30;
            shared[3] = 40;
            image.input = shared;
            job = new ShaderJob(shader, shared, 1, 1);
            job.start(true);
            trace("shared", shared.length, shared[0], shared[1]);
            try
            {
                job.start(true);
            }
            catch (tooShort:ArgumentError)
            {
                trace("short", tooShort.errorID, shared.length, shared[0]);
            }

            // EN: Reject nonfinite cells before changing target.
            // RU: Отвергнуть неконечные ячейки до изменения цели.
            var invalid:Vector.<Number> = new Vector.<Number>(4);
            invalid[0] = Number.NaN;
            image.input = invalid;
            job.target = result;
            try
            {
                job.start(true);
            }
            catch (notFinite:ArgumentError)
            {
                trace("finite", notFinite.errorID, result.length, result[0]);
            }
            for (var channels:int = 1; channels <= 4; channels++)
            {
                verifyWideChannels(channels);
            }
            verifyWideChannels(1, true);
            verifyPaddingFailure(false);
            verifyPaddingFailure(true);
            verifyWideChannels(1, true, 75);
            verifyLateFailure();
        }


        // EN: Two rows contain rowCells declared cells each. Full RGBA sample
        // writes and a padded uniform must not expand the public result.
        // RU: Две строки содержат по rowCells объявленных ячеек. Записи
        // выборки RGBA и дополнение параметра не расширяют публичный результат.
        private function verifyWideChannels(channels:int, physical:Boolean = false,
            rowCells:int = 12):void
        {
            var width:int = rowCells / channels;
            var count:int = rowCells * 2;
            var input:Vector.<Number> = new Vector.<Number>(count);
            for (var i:int = 0; i < input.length; i++)
            {
                input[i] = i + 1;
            }
            var shader:Shader = new Shader(wideProgram(channels, physical));
            var image:ShaderInput = shader.data.image;
            image.width = width;
            image.height = 2;
            image.input = input;
            shader.data.divisor.value = [2];
            var vector:Vector.<Number> = new Vector.<Number>();
            var bytes:ByteArray = new ByteArray();
            bytes.endian = Endian.LITTLE_ENDIAN;
            new ShaderJob(shader, vector, width, 2).start(true);
            new ShaderJob(shader, bytes, width, 2).start(true);
            var correct:Boolean = vector.length == count && bytes.length == count * 4;
            for (i = 0; i < count; i++)
            {
                var cell:Number = bytes.readFloat();
                correct = correct && vector[i] == (i + 1) / 2 && cell == vector[i];
            }
            trace(physical ? "wide-padding" : "wide", channels, width, vector.length, bytes.length, correct);
        }


        // EN: Expose the formerly unused channels or set the real divisor
        // to zero. Both cases must fail without replacing the target.
        // RU: Открыть прежде неиспользуемые каналы или обнулить реальный
        // делитель. Оба случая должны отказать без замены цели.
        private function verifyPaddingFailure(expose:Boolean):void
        {
            var shader:Shader = new Shader(wideProgram(1, true, expose));
            var image:ShaderInput = shader.data.image;
            image.width = 1;
            image.height = 1;
            var input:Vector.<Number> = new Vector.<Number>(1);
            input[0] = 6;
            image.input = input;
            shader.data.divisor.value = [expose ? 2 : 0];
            var target:Vector.<Number> = new Vector.<Number>(2);
            target[0] = 91;
            target[1] = 92;
            try
            {
                new ShaderJob(shader, target, 1, 1).start(true);
                trace("unexpected-padding-success", expose);
            }
            catch (error:ArgumentError)
            {
                trace("padding-error", expose, error.errorID, target.length, target[0], target[1]);
            }
        }


        // EN: Fail after the first 64-sample slice, then rerun the same job
        // with a valid source. No partially computed Vector becomes visible.
        // RU: Отказать после первой порции из 64 отсчётов, затем повторить
        // задание с верным источником. Частично вычисленный Vector не виден.
        private function verifyLateFailure():void
        {
            var shader:Shader = new Shader(wideProgram(1, false, false, true));
            var image:ShaderInput = shader.data.image;
            image.width = 65;
            image.height = 2;
            var source:Vector.<Number> = new Vector.<Number>(130);
            for (var i:int = 0; i < source.length; i++)
            {
                source[i] = 2;
            }
            source[70] = 0;
            image.input = source;
            var target:Vector.<Number> = new Vector.<Number>(2);
            target[0] = 91;
            target[1] = 92;
            var job:ShaderJob = new ShaderJob(shader, target, 65, 2);
            try
            {
                job.start(true);
                trace("unexpected-late-success");
            }
            catch (e:ArgumentError)
            {
                trace("late-error", e.errorID, target.length, target[0], target[1]);
            }
            source[70] = 4;
            job.start(true);
            trace("late-retry", target.length, target[0], target[70], target[129]);
        }


        // EN: Emit a full-width sample; physical selects RGBA division
        // instead of broadcasting the divisor's R lane, expose selects RGBA
        // output instead of the declared texture width. reciprocal selects RCP(R).
        // RU: Записать полную выборку; physical выбирает деление RGBA
        // вместо размножения R делителя, expose выбирает выход RGBA
        // вместо объявленной ширины текстуры; reciprocal выбирает RCP(R).
        private function wideProgram(channels:int, physical:Boolean = false,
            expose:Boolean = false, reciprocal:Boolean = false):ByteArray
        {
            var b:ByteArray = new ByteArray();
            b.endian = Endian.LITTLE_ENDIAN;
            b.writeByte(0xa5);
            b.writeInt(1);
            parameter(b, 1, 2, 0, "_OutCoord");
            parameter(b, 1, 1, 1, "divisor", 15);
            parameter(b, 2, expose ? 4 : channels, 2, "output");
            b.writeByte(0xa3);
            b.writeByte(7);
            b.writeByte(channels);
            b.writeUTFBytes("image");
            b.writeByte(0);
            b.writeByte(0x30);
            b.writeShort(2);
            b.writeByte(0xf1);
            b.writeShort(0);
            b.writeByte(0x10);
            b.writeByte(7);
            b.writeByte(reciprocal ? 0x04 : 0x05);
            b.writeShort(2);
            b.writeByte(reciprocal ? 0x80 : 0xf3);
            b.writeShort(reciprocal ? 2 : 1);
            b.writeByte(physical ? 0x1b : 0);
            b.writeByte(0);
            return b;
        }


        // EN: Emit a typed PBJ register declaration.
        // RU: Записать типизированное объявление регистра PBJ.
        private function parameter(b:ByteArray, qualifier:int, channels:int,
            reg:int, name:String, mask:int = 0):void
        {
            b.writeByte(0xa1);
            b.writeByte(qualifier);
            b.writeByte(channels);
            b.writeShort(reg);
            b.writeByte(mask ? mask : 15 & (15 << (4 - channels)));
            b.writeUTFBytes(name);
            b.writeByte(0);
        }


        // EN: Build one nearest or linear sample from texture index 7.
        // RU: Сформировать ближайшую или линейную выборку текстуры с индексом 7.
        private function program(channels:int, linear:Boolean, transpose:Boolean):ByteArray
        {
            var b:ByteArray = new ByteArray();
            b.endian = Endian.LITTLE_ENDIAN;
            b.writeByte(0xa5);
            b.writeInt(1);
            parameter(b, 1, 2, 0, "_OutCoord");
            parameter(b, 2, channels, 1, "output");
            b.writeByte(0xa3);
            b.writeByte(7);
            b.writeByte(channels);
            b.writeUTFBytes("image");
            b.writeByte(0);
            b.writeByte(linear ? 0x31 : 0x30);
            b.writeShort(1);
            b.writeByte((15 & (15 << (4 - channels))) << 4);
            b.writeShort(0);
            b.writeByte(transpose ? 0x40 : 0x10);
            b.writeByte(7);
            return b;
        }
    }
}
