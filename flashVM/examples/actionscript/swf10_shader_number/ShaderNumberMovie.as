// Copyright (c) 2026 bhgv
// EN: Mixed numeric ShaderData uniforms, default metadata and atomic failure.
// RU: Смешанные числовые параметры ShaderData, исходные значения и атомарный отказ.
package
{
    import flash.display.MovieClip;
    import flash.display.Shader;
    import flash.display.ShaderJob;
    import flash.display.ShaderParameter;
    import flash.utils.ByteArray;
    import flash.utils.Endian;


    public final class ShaderNumberMovie extends MovieClip
    {
        // EN: Build a two-pixel job, run defaults, override numbers and
        // reject invalid inputs without changing the last target.
        // RU: Создать задание для двух пикселей, проверить умолчания,
        // заменить числа и отвергнуть неверные входы с сохранением цели.
        public function ShaderNumberMovie()
        {
            super();
            var shader:Shader = new Shader(program()); // EN/RU: parse authored PBJ / разобрать PBJ.
            var integers:ShaderParameter = shader.data.ints; // EN/RU: int2 input / вход.
            var flags:ShaderParameter = shader.data.flags; // EN/RU: bool input / вход.
            var target:Vector.<Number> = new Vector.<Number>(); // EN/RU: owned output / цель.
            var job:ShaderJob = new ShaderJob(shader, target, 2, 1); // EN/RU: two samples / два отсчёта.
            // EN: Restore wire default explicitly; the original register
            // values are -7, 3 and a raw bool -2.
            // RU: Явно восстановить исходные значения: -7, 3 и сырой bool -2.
            integers.value = null;
            flags.value = null;
            job.start(true);
            trace("defaults", target.length, target[0], target[1], target[2], target[3], target[7]);
            integers.value = [32767, -32768];
            flags.value = [4];
            job.start(true);
            trace("uniforms", target.length, target[0], target[1], target[2], target[3], target[7]);
            integers.value = [32768, 0];
            verifyFailure(job, target, "range");
            integers.value = [1.5, 0];
            verifyFailure(job, target, "fraction");
            integers.value = [1];
            verifyFailure(job, target, "arity");
        }


        // EN: The rejected job must not alter any previously published pixel.
        // RU: Отказ задания не должен изменять ранее опубликованные пиксели.
        private function verifyFailure(job:ShaderJob, target:Vector.<Number>, label:String):void
        {
            try
            {
                job.start(true);
                trace("unexpected success", label);
            }
            catch (e:Error)
            {
                trace(label, target.length, target[0], target[1], target[2], target[7]);
            }
        }


        // EN: Declare scalar/vector bank, with explicit mask and name.
        // RU: Объявить скалярный/векторный банк, явные маску и имя.
        private function parameter(b:ByteArray, qualifier:int, type:int, reg:int,
            mask:int, label:String):void
        {
            b.endian = Endian.LITTLE_ENDIAN;
            b.writeByte(0xa1);
            b.writeByte(qualifier);
            b.writeByte(type);
            b.writeShort(reg);
            b.writeByte(mask);
            b.writeUTFBytes(label);
            b.writeByte(0);
        }


        // EN: PBJ integer metadata uses signed, little-endian 16-bit cells.
        // RU: Целые метаданные PBJ — знаковые 16-битные ячейки little-endian.
        private function defaultValue(b:ByteArray, type:int, values:Array):void
        {
            b.writeByte(0xa2);
            b.writeByte(type);
            b.writeUTFBytes("defaultValue");
            b.writeByte(0);
            b.endian = Endian.LITTLE_ENDIAN;
            for (var i:int = 0; i < values.length; i++)
            {
                b.writeShort(values[i]);
            }
            b.endian = Endian.LITTLE_ENDIAN;
        }


        // EN: Append one ordinary 8-byte wire instruction; mode encodes
        // destination mask/source width, swizzle selects source lanes.
        // RU: Добавить 8-байтовую команду: mode кодирует маску назначения
        // и ширину источника, swizzle выбирает каналы чтения.
        private function operation(b:ByteArray, code:int, dst:int, mode:int,
            src:int, swizzle:int):void
        {
            b.writeByte(code);
            b.writeShort(dst);
            b.writeByte(mode);
            b.writeShort(src);
            b.writeByte(swizzle);
            b.writeByte(0);
        }


        // EN: Float and integer bank both use index 1. Convert integer lanes
        // only at the output boundary; copy the float x coordinate separately.
        // RU: Float- и int-банк используют индекс 1. Целые преобразуются лишь
        // на выходе; координата x float копируется отдельно.
        private function program():ByteArray
        {
            var b:ByteArray = new ByteArray();
            b.endian = Endian.LITTLE_ENDIAN;
            b.writeByte(0xa5);
            b.writeInt(1);
            parameter(b, 1, 9, 0x8001, 12, "ints");
            defaultValue(b, 9, [-7, 3]);
            parameter(b, 1, 13, 0x8002, 8, "flags");
            defaultValue(b, 13, [-2]);
            parameter(b, 1, 2, 1, 12, "_OutCoord");
            parameter(b, 2, 4, 0, 15, "output");
            operation(b, 0x1f, 0, 0xc1, 0x8001, 0x10);
            operation(b, 0x1f, 0, 0x20, 0x8002, 0);
            operation(b, 0x1d, 0, 0x10, 1, 0);
            return b;
        }
    }
}
