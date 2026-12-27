// Copyright (c) 2026 bhgv
// EN: Source-built PBJ coordinate shader, executed to raw numeric targets.
// RU: Шейдер координат PBJ из исходников, исполняемый в числовые цели.
package
{
    import flash.display.MovieClip;
    import flash.display.Shader;
    import flash.display.ShaderJob;
    import flash.display.ShaderParameter;
    import flash.utils.ByteArray;
    import flash.utils.Endian;


    public final class ShaderJobMovie extends MovieClip
    {
        public function ShaderJobMovie()
        {
            super();
            var shader:Shader = new Shader(program());
            var gain:ShaderParameter = shader.data.gain;
            gain.value = [2, 4];
            var bytes:ByteArray = new ByteArray();
            bytes.length = 40;
            bytes[39] = 90;
            bytes.position = 3;
            var job:ShaderJob = new ShaderJob(shader, bytes, 2, 2);
            trace("initial", job.width, job.height, job.progress,
                job.shader === shader, job.target === bytes);

            // EN: Raw bytes have little-endian binary32 words independent
            // of the target's byte order. Preserve existing tail and cursor.
            // RU: Сырые байты — LE binary32 независимо от порядка цели.
            // Сохраняются существующий хвост и позиция.
            job.start(true);
            trace("bytes", bytes.length, bytes.position, bytes.endian, bytes[39], job.progress);
            bytes.position = 0;
            bytes.endian = Endian.LITTLE_ENDIAN;
            trace("pixels", bytes.readFloat(), bytes.readFloat(), bytes.readFloat(),
                bytes.readFloat(), bytes.readFloat(), bytes.readFloat(),
                bytes.readFloat(), bytes.readFloat());

            var values:Vector.<Number> = new Vector.<Number>();
            job.target = values;
            job.start(true);
            trace("vector", values.length, values[0], values[1], values[6], values[7]);

            // EN: Fixed-size or malformed input errors leave the target intact.
            // RU: Ошибки фиксированного размера или входа сохраняют цель.
            var fixed:Vector.<Number> = new Vector.<Number>(7, true);
            fixed[0] = 77;
            job.target = fixed;
            try
            {
                job.start(true);
            }
            catch (fixedError:Error)
            {
                trace("fixed", fixed.length, fixed[0]);
            }
            job.target = values;
            // EN: A short float2 array supplies zero for its second lane.
            // RU: Короткий массив float2 подставляет ноль во второй канал.
            gain.value = [2];
            job.start(true);
            trace("short input", values.length, values[0], values[1], values[7]);
            gain.value = [2, "bad"];
            try
            {
                job.start(true);
            }
            catch (inputError:Error)
            {
                trace("input", values.length, values[0], values[7]);
            }

            // EN: Null parameter value restores the original wire default.
            // RU: Null у параметра восстанавливает исходное значение формата.
            gain.value = null;
            job.start(true);
            trace("defaults", values.length, values[0], values[1], values[6], values[7]);
            // EN: A dynamic member replacement is not a ShaderParameter.
            // RU: Замена динамического поля не является ShaderParameter.
            shader.data.gain = [20, 40];
            job.start(true);
            trace("replaced", values.length, values[0], values[1], values[6], values[7]);
            try
            {
                job.start(false);
            }
            catch (asyncError:Error)
            {
                trace("async rejected", values[0], job.progress);
            }
            job.cancel();
            trace("cancel idle", job.progress);
            job.width = 0;
            try
            {
                job.start(true);
            }
            catch (sizeError:Error)
            {
                trace("size", values.length, values[0]);
            }
        }


        // EN: Write float2 register declaration with R/G mask.
        // RU: Записать объявление float2 регистра с маской R/G.
        private function parameter(b:ByteArray, q:int, reg:int, label:String):void
        {
            b.endian = Endian.LITTLE_ENDIAN;
            b.writeByte(0xa1);
            b.writeByte(q);
            b.writeByte(2);
            b.writeShort(reg);
            b.writeByte(12);
            b.writeUTFBytes(label);
            b.writeByte(0);
        }


        // EN: Emit an admitted two-channel operation with R,G source swizzle.
        // RU: Записать допущенную двухканальную команду с R,G swizzle.
        private function operation(b:ByteArray, op:int, dst:int, src:int):void
        {
            b.endian = Endian.LITTLE_ENDIAN;
            b.writeByte(op);
            b.writeShort(dst);
            b.writeByte((12 << 4) | 1);
            b.writeShort(src);
            b.writeByte(0x10);
            b.writeByte(0);
        }


        // EN: out = _OutCoord + gain. Write typed metadata and instructions.
        // RU: out = _OutCoord + gain. Записать типизированные метаданные и команды.
        private function program():ByteArray
        {
            var b:ByteArray = new ByteArray();
            b.endian = Endian.LITTLE_ENDIAN;
            b.writeByte(0xa5);
            b.writeInt(1);
            parameter(b, 1, 0, "_OutCoord");
            parameter(b, 1, 1, "gain");
            b.writeByte(0xa2);
            b.writeByte(2);
            b.writeUTFBytes("defaultValue");
            b.writeByte(0);
            b.endian = Endian.BIG_ENDIAN;
            b.writeFloat(1);
            b.writeFloat(3);
            parameter(b, 2, 2, "output");
            operation(b, 0x1d, 2, 0);
            operation(b, 1, 2, 1);
            return b;
        }
    }
}
