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
            var shader:Shader = new Shader(this.program()); // EN/RU: parse authored PBJ / разобрать PBJ.
            var integers:ShaderParameter = shader.data.ints; // EN/RU: int2 input / вход.
            var flags:ShaderParameter = shader.data.flags; // EN/RU: bool input / вход.
            var target:* = new Vector.<Number>(); // EN/RU: owned output / цель.
            var job:ShaderJob = new ShaderJob(shader, target, 2, 1); // EN/RU: two samples / два отсчёта.
            // EN: Restore wire default explicitly; the original register
            // values are -7, 3 and a raw bool -2.
            // RU: Явно восстановить исходные значения: -7, 3 и сырой bool -2.
            integers.value = null;
            flags.value = null;
            job.start(true);
            this.traceWide("defaults", target);
            integers.value = [32767, -32768];
            flags.value = [4];
            job.start(true);
            this.traceWide("uniforms", target);
            integers.value = [32768, 0];
            this.verifyFailure(job, target, "range");
            // EN: Numeric fractions truncate toward zero; short arrays and
            // holes are distinct from explicit nonnumeric cells.
            // RU: Дробные числа усекаются к нулю; короткие массивы и
            // пропуски отличаются от явно нечисловых ячеек.
            integers.value = [1.9, -2.9];
            flags.value = [-0.9];
            job.start(true);
            this.traceWide("fraction", target);
            integers.value = [-3.8];
            flags.value = [];
            job.start(true);
            this.traceWide("short", target);
            var sparse:Array = [];
            sparse[1] = -9;
            integers.value = sparse;
            flags.value = [-4, "ignored"];
            job.start(true);
            this.traceWide("holes", target);
            integers.value = [4, -5, "ignored"];
            flags.value = [2, "ignored"];
            job.start(true);
            this.traceWide("extra", target);

            // EN: Replacing the descriptor itself restores wire defaults;
            // restoring the original descriptor restores its private value.
            // RU: Замена самого дескриптора восстанавливает умолчания;
            // возврат исходного дескриптора возвращает его частное значение.
            shader.data.ints = [200, 201];
            shader.data.flags = 9;
            job.start(true);
            this.traceWide("replaced", target);
            var params:* = shader.data;
            delete params.ints;
            delete params.flags;
            job.start(true);
            this.traceWide("deleted", target);
            shader.data.ints = integers;
            shader.data.flags = flags;
            job.start(true);
            this.traceWide("restored", target);
            integers.value = ["bad", 0];
            this.verifyFailure(job, target, "type");
            integers.value = [null, 0];
            this.verifyFailure(job, target, "null cell");
            integers.value = [Number.NaN, 0];
            this.verifyFailure(job, target, "nonfinite");
            this.checkBooleanOperations();
            this.checkBooleanReductions();
        }


        // EN: Execute two-lane XOR and B2I through the shared numeric plan.
        // RU: Исполнить двухканальные XOR и B2I через общий числовой план.
        private function checkBooleanOperations():void
        {
            var b:ByteArray = new ByteArray();
            b.endian = Endian.LITTLE_ENDIAN;
            b.writeByte(0xa5);
            b.writeInt(1);
            this.parameter(b, 1, 14, 0x8001, 12, "lhs");
            this.parameter(b, 1, 14, 0x8002, 12, "rhs");
            this.parameter(b, 2, 2, 0, 12, "output");
            this.operation(b, 0x2f, 0x8001, 0xc1, 0x8002, 0x10);
            this.operation(b, 0x3a, 0x8003, 0xc1, 0x8001, 0x10);
            this.operation(b, 0x1f, 0, 0xc1, 0x8003, 0x10);

            var shader:Shader = new Shader(b);
            var lhs:ShaderParameter = shader.data.lhs;
            var rhs:ShaderParameter = shader.data.rhs;
            var target:* = new Vector.<Number>();
            var job:ShaderJob = new ShaderJob(shader, target, 2, 1);
            lhs.value = [0, 1];
            rhs.value = [1, 1];
            job.start(true);
            this.tracePair("boolean xor", target);
            lhs.value = [1, 1];
            rhs.value = [1, 0];
            job.start(true);
            this.tracePair("boolean updated", target);
            // EN: A noncanonical second lane must not replace the target.
            // RU: Неканонический второй канал не должен заменять результат.
            rhs.value = [0, 2];
            try
            {
                job.start(true);
                trace("unexpected boolean success");
            }
            catch (e:Error)
            {
                this.tracePair("boolean rejected", target);
            }
        }


        // EN: Reduction of four canonical bool cells to two scalar results.
        // RU: Свёртка четырёх канонических bool-ячеек в два скаляра.
        private function checkBooleanReductions():void
        {
            var b:ByteArray = new ByteArray();
            b.endian = Endian.LITTLE_ENDIAN;
            b.writeByte(0xa5);
            b.writeInt(1);
            this.parameter(b, 1, 16, 0x8001, 15, "bits");
            this.parameter(b, 2, 2, 0, 12, "output");
            this.operation(b, 0x3d, 0x8002, 0x83, 0x8001, 0xe4);
            this.operation(b, 0x3e, 0x8002, 0x43, 0x8001, 0xe4);
            this.operation(b, 0x1f, 0, 0xc1, 0x8002, 0x10);

            var shader:Shader = new Shader(b);
            var bits:ShaderParameter = shader.data.bits;
            var target:* = new Vector.<Number>();
            var job:ShaderJob = new ShaderJob(shader, target, 2, 1);
            bits.value = [0, 0, 0, 0];
            job.start(true);
            this.tracePair("reduce none", target);
            bits.value = [1, 0, 1, 0];
            job.start(true);
            this.tracePair("reduce some", target);
            bits.value = [1, 1, 1, 1];
            job.start(true);
            this.tracePair("reduce all", target);
            // EN: Even after ANY is decided, validate the final swizzled cell.
            // RU: Даже после определения ANY проверить последнюю ячейку swizzle.
            bits.value = [2, 0, 0, 1];
            try
            {
                job.start(true);
                trace("unexpected reduction success");
            }
            catch (e:Error)
            {
                this.tracePair("reduce rejected", target);
            }
        }


        // EN: Trace a float4 job's lane count, first pixel and second pixel's final lane.
        // RU: Вывести число каналов float4, первый пиксель и последний канал второго.
        private function traceWide(label:String, target:*):void
        {
            trace(label + " " + target.length + " " + target[0] + " " + target[1] +
                " " + target[2] + " " + target[3] + " " + target[7]);
        }


        // EN: Trace both pixels of a two-lane job.
        // RU: Вывести оба пикселя задания с двумя каналами.
        private function tracePair(label:String, target:*):void
        {
            trace(label + " " + target.length + " " + target[0] + " " + target[1] +
                " " + target[2] + " " + target[3]);
        }


        // EN: The rejected job must not alter any previously published pixel.
        // RU: Отказ задания не должен изменять ранее опубликованные пиксели.
        private function verifyFailure(job:ShaderJob, target:*, label:String):void
        {
            try
            {
                job.start(true);
                trace("unexpected success" + " " + label);
            }
            catch (e:Error)
            {
                trace(label + " " + target.length + " " + target[0] + " " + target[1] + " " + target[2] + " " + target[7]);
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
            var i:int = 0;
            for (i = 0; i < values.length; i++)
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
            this.parameter(b, 1, 9, 0x8001, 12, "ints");
            this.defaultValue(b, 9, [-7, 3]);
            this.parameter(b, 1, 13, 0x8002, 8, "flags");
            this.defaultValue(b, 13, [-2]);
            this.parameter(b, 1, 2, 1, 12, "_OutCoord");
            this.parameter(b, 2, 4, 0, 15, "output");
            this.operation(b, 0x1f, 0, 0xc1, 0x8001, 0x10);
            this.operation(b, 0x1f, 0, 0x20, 0x8002, 0);
            this.operation(b, 0x1d, 0, 0x10, 1, 0);
            return b;
        }
    }
}
