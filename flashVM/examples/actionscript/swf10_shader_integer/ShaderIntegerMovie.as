// Copyright (c) 2026 bhgv
// EN: Source-generated checked PBJ integer operations and historical logic.
// RU: Проверенная целая арифметика PBJ из исходников и историческая логика.
package
{
    import flash.display.MovieClip;
    import flash.display.Shader;
    import flash.display.ShaderJob;
    import flash.utils.ByteArray;
    import flash.utils.Endian;


    public final class ShaderIntegerMovie extends MovieClip
    {
        // EN: Verify signed division, remainder, historical logic and atomic failure.
        // RU: Проверить знаковые деление, остаток, историческую логику и атомарный отказ.
        public function ShaderIntegerMovie()
        {
            super();
            var target:* = new Vector.<Number>();
            var job:ShaderJob = new ShaderJob(new Shader(this.program(0)), target, 1, 1);
            job.start(true);
            trace("arithmetic" + " " + target[0] + " " + target[1] + " " + target[2] + " " + target[3]);
            job.shader = new Shader(this.program(1));
            job.start(true);
            trace("logic" + " " + target[0] + " " + target[1] + " " + target[2] + " " + target[3]);
            job.shader = new Shader(this.program(2));
            try
            {
                job.start(true);
                trace("unexpected overflow");
            }
            catch (e:Error)
            {
                trace("overflow" + " " + target.length + " " + target[0] + " " + target[1] + " " + target[2] + " " + target[3]);
            }
        }


        // EN: Emit an ordinary operation with explicit lane mode and source word.
        // RU: Записать обычную команду с режимом каналов и словом источника.
        private function operation(b:ByteArray, op:int, dst:int, mode:int, src:int):void
        {
            b.writeByte(op);
            b.writeShort(dst);
            b.writeByte(mode);
            b.writeShort(src);
            b.writeByte(0);
            b.writeByte(0);
        }


        // EN: Write signed32 constant into the first lane of an integer register.
        // RU: Записать константу signed32 в первый канал целого регистра.
        private function integerLoad(b:ByteArray, reg:int, value:int):void
        {
            b.writeByte(0x32);
            b.writeShort(reg);
            b.writeByte(0x80);
            b.writeInt(value);
        }


        // EN: Copy i1.r, apply binary opcode against i2.r, and expose result.
        // RU: Скопировать i1.r, применить бинарный код к i2.r, вернуть результат.
        private function binary(b:ByteArray, op:int, laneMask:int):void
        {
            this.operation(b, 0x1d, 0x8003, 0x80, 0x8001);
            this.operation(b, op, 0x8003, 0x80, 0x8002);
            this.operation(b, 0x1f, 0, laneMask, 0x8003);
        }


        // EN: Build a program with one public float4 output and private int temporaries.
        // RU: Сформировать программу с одним float4-выходом и временными int.
        private function program(mode:int):ByteArray
        {
            var b:ByteArray = new ByteArray();
            b.endian = Endian.LITTLE_ENDIAN;
            b.writeByte(0xa5);
            b.writeInt(1);
            b.writeByte(0xa1);
            b.writeByte(2);
            b.writeByte(4);
            b.writeShort(0);
            b.writeByte(15);
            b.writeUTFBytes("output");
            b.writeByte(0);
            this.integerLoad(b, 0x8001, mode == 2 ? 2147483647 : -7);
            this.integerLoad(b, 0x8002, mode == 2 ? 1 : 3);
            if (mode == 0)
            {
                this.binary(b, 0x05, 0x80);
                this.binary(b, 0x08, 0x40);
                this.binary(b, 0x03, 0x20);
                this.binary(b, 0x01, 0x10);
            }
            else if (mode == 1)
            {
                this.operation(b, 0x2c, 0x8003, 0x80, 0x8001);
                this.operation(b, 0x1f, 0, 0x80, 0x8003);
                this.operation(b, 0x39, 0x8003, 0x80, 0x8001);
                this.operation(b, 0x1f, 0, 0x40, 0x8003);
                this.operation(b, 0x38, 0, 0x20, 0x8003);
                this.binary(b, 0x2d, 0x10);
            }
            else
            {
                this.binary(b, 0x01, 0x80);
                this.binary(b, 0x02, 0x40);
                this.binary(b, 0x09, 0x20);
                this.binary(b, 0x0a, 0x10);
            }
            return b;
        }
    }
}
