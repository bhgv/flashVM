// Copyright (c) 2026 bhgv
// EN: Source-generated matrix uniforms in the common ShaderJob CPU backend.
// RU: Матричные параметры из исходников в общем CPU-backend ShaderJob.
package
{
    import flash.display.MovieClip;
    import flash.display.Shader;
    import flash.display.ShaderJob;
    import flash.utils.ByteArray;
    import flash.utils.Endian;


    public final class ShaderMatrixMovie extends MovieClip
    {
        public function ShaderMatrixMovie()
        {
            super();
            var target:Vector.<Number> = new Vector.<Number>();
            var shader:Shader = new Shader(program(0x22));
            shader.data.matrix.value = [1, 3, 2, 4];
            shader.data.vector.value = [5, 6];
            var job:ShaderJob = new ShaderJob(shader, target, 1, 1);
            job.start(true);
            trace("matrix vector", target.length, target[0], target[1]);

            shader = new Shader(program(0x21));
            shader.data.matrix.value = [1, 3, 2, 4];
            shader.data.vector.value = [5, 6];
            job.shader = shader;
            job.start(true);
            trace("vector matrix", target[0], target[1]);

            shader.data.matrix.value = null;
            job.start(true);
            trace("default", target[0], target[1]);

            shader = new Shader(program(0x22, 3));
            shader.data.matrix.value = [1, 0, 0, 0, 2, 0, 0, 0, 3];
            shader.data.vector.value = [4, 5, 6];
            job.shader = shader;
            job.start(true);
            trace("matrix3", target.length, target[0], target[1], target[2]);

            shader = new Shader(program(0x22, 4));
            shader.data.matrix.value = [1, 0, 0, 0, 0, 2, 0, 0,
                                        0, 0, 3, 0, 0, 0, 0, 4];
            shader.data.vector.value = [2, 3, 4, 5];
            job.shader = shader;
            job.start(true);
            trace("matrix4", target.length, target[0], target[1], target[2], target[3]);

            // EN: A short column-major matrix fills missing cells with zero.
            // An explicit nonnumeric value still fails without publication.
            // RU: Короткая матрица по столбцам дополняется нулями.
            // Явная нечисловая ячейка по-прежнему отвергается без публикации.
            shader.data.matrix.value = [1, 2, 3];
            job.start(true);
            trace("short matrix", target.length, target[0], target[1], target[2], target[3]);
            try
            {
                shader.data.matrix.value = [1, 2, "bad"];
                job.start(true);
                trace("unexpected type");
            }
            catch (e:Error)
            {
                trace("type", target.length, target[0], target[1], target[2], target[3]);
            }
        }


        // EN: Type and mask are different for matrix declarations.
        // RU: Тип и маска различаются для матричных объявлений.
        private function parameter(b:ByteArray, q:int, type:int, reg:int,
                                   mask:int, name:String):void
        {
            b.writeByte(0xa1);
            b.writeByte(q);
            b.writeByte(type);
            b.writeShort(reg);
            b.writeByte(mask);
            b.writeUTFBytes(name);
            b.writeByte(0);
        }


        // EN: Matrix mode occupies bits 2..3, destination mask high nibble.
        // RU: Матричный режим занимает биты 2..3, маска назначения — старший полубайт.
        private function operation(b:ByteArray, op:int, dst:int, src:int,
                                   mode:int, swizzle:int):void
        {
            b.writeByte(op);
            b.writeShort(dst);
            b.writeByte(mode);
            b.writeShort(src);
            b.writeByte(swizzle);
            b.writeByte(0);
        }


        // EN: Pack matrix2x2 into one register, larger ones into columns.
        // RU: Упаковать matrix2x2 в один регистр, большие — по столбцам.
        private function program(op:int, side:int = 2):ByteArray
        {
            var b:ByteArray = new ByteArray();
            b.endian = Endian.LITTLE_ENDIAN;
            b.writeByte(0xa5);
            b.writeInt(1);
            var lanes:int = (15 << (4 - side)) & 15;
            parameter(b, 1, side + 3, 0, side, "matrix");
            if (side == 2)
            {
                b.writeByte(0xa2);
                b.writeByte(5);
                b.writeUTFBytes("defaultValue");
                b.writeByte(0);
                b.endian = Endian.BIG_ENDIAN;
                b.writeFloat(1);
                b.writeFloat(0);
                b.writeFloat(0);
                b.writeFloat(2);
                b.endian = Endian.LITTLE_ENDIAN;
            }
            parameter(b, 1, side, 8, lanes, "vector");
            parameter(b, 2, side, 12, lanes, "output");
            operation(b, 0x1d, 12, 8, (lanes << 4) | (side - 1), 0x1b);
            operation(b, op, 12, 0, (lanes << 4) | ((side - 1) << 2), 0);
            return b;
        }
    }
}
