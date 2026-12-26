// Copyright (c) 2026 bhgv
// EN: Source-generated typed PBJ registers through the shared ShaderJob.
// RU: Типизированные регистры PBJ из исходников через общий ShaderJob.
package
{
    import flash.display.MovieClip;
    import flash.display.Shader;
    import flash.display.ShaderJob;
    import flash.utils.ByteArray;
    import flash.utils.Endian;


    public final class ShaderTypedMovie extends MovieClip
    {
        // EN: Exercise both banks, conversions, comparisons and failed publication.
        // RU: Проверить оба банка, преобразования, сравнения и отказ публикации.
        public function ShaderTypedMovie()
        {
            super();
            var target:Vector.<Number> = new Vector.<Number>();
            var shader:Shader = new Shader(conversion(0x1e));
            shader.data.value.value = [-2.5, 2.5, 0, 0.4];
            var job:ShaderJob = new ShaderJob(shader, target, 1, 1);
            job.start(true);
            trace("round", target.length, target[0], target[1], target[2], target[3]);

            shader = new Shader(conversion(0x37));
            shader.data.value.value = [-2.5, 2.5, 0, 0.4];
            job.shader = shader;
            job.start(true);
            trace("bool", target[0], target[1], target[2], target[3]);

            shader = new Shader(comparisons());
            shader.data.value.value = [-3, 2];
            job.shader = shader;
            job.start(true);
            trace("compare", target[0], target[1], target[2], target[3]);

            shader = new Shader(conversion(0x1e));
            shader.data.value.value = [1, 2, 3, 2147483648];
            job.shader = shader;
            try
            {
                job.start(true);
                trace("unexpected overflow");
            }
            catch (e:Error)
            {
                trace("overflow", target.length, target[0], target[1], target[2], target[3]);
            }
        }


        // EN: Create version-one PBJ, with little-endian register words.
        // RU: Создать PBJ версии 1 со словами регистров little-endian.
        private function header():ByteArray
        {
            var b:ByteArray = new ByteArray();
            b.endian = Endian.LITTLE_ENDIAN;
            b.writeByte(0xa5);
            b.writeInt(1);
            return b;
        }


        // EN: Declare public float cells with qualifier q, register, count, name.
        // RU: Объявить публичные float-ячейки с квалификатором, регистром, числом и именем.
        private function parameter(b:ByteArray, q:int, reg:int, count:int, name:String):void
        {
            b.writeByte(0xa1);
            b.writeByte(q);
            b.writeByte(count);
            b.writeShort(reg);
            b.writeByte((15 << (4 - count)) & 15);
            b.writeUTFBytes(name);
            b.writeByte(0);
        }


        // EN: Emit opcode, bank-tagged operands, lane mode and source swizzle.
        // RU: Записать код, операнды с банком, режим каналов и перестановку источника.
        private function operation(b:ByteArray, op:int, dst:int, mode:int,
                                   src:int, swizzle:int):void
        {
            b.writeByte(op);
            b.writeShort(dst);
            b.writeByte(mode);
            b.writeShort(src);
            b.writeByte(swizzle);
            b.writeByte(0);
        }


        // EN: Write signed immediate n to the first lane of an integer register.
        // RU: Записать знаковую константу n в первый канал целого регистра.
        private function integerLoad(b:ByteArray, reg:int, n:int):void
        {
            b.writeByte(0x32);
            b.writeShort(reg);
            b.writeByte(0x80);
            b.writeInt(n);
        }


        // EN: Convert four inputs to int or bool, reverse in place, convert to float.
        // RU: Преобразовать четыре входа в int или bool, переставить, вернуть во float.
        private function conversion(op:int):ByteArray
        {
            var b:ByteArray = header();
            parameter(b, 1, 0, 4, "value");
            parameter(b, 2, 1, 4, "output");
            operation(b, op, 0x8000, 0xf3, 0, 0x1b);
            operation(b, 0x1d, 0x8000, 0xf3, 0x8000, 0xe4);
            operation(b, 0x1f, 1, 0xf3, 0x8000, 0x1b);
            return b;
        }


        // EN: Compare float and int scalars; copy the implicit i0.r to output lanes.
        // RU: Сравнить float и int скаляры; скопировать неявный i0.r в каналы выхода.
        private function comparisons():ByteArray
        {
            var b:ByteArray = header();
            parameter(b, 1, 0, 2, "value");
            parameter(b, 2, 1, 4, "output");
            integerLoad(b, 0x8001, -3);
            integerLoad(b, 0x8002, 2);
            operation(b, 0x28, 0, 0x80, 0, 0x40);
            operation(b, 0x1f, 1, 0x80, 0x8000, 0);
            operation(b, 0x29, 0x8001, 0x80, 0x8002, 0);
            operation(b, 0x1f, 1, 0x40, 0x8000, 0);
            operation(b, 0x2a, 0, 0x80, 0, 0x40);
            operation(b, 0x1f, 1, 0x20, 0x8000, 0);
            operation(b, 0x2b, 0x8001, 0x80, 0x8002, 0);
            operation(b, 0x1f, 1, 0x10, 0x8000, 0);
            return b;
        }
    }
}
