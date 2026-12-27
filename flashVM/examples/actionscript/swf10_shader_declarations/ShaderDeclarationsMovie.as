// Copyright (c) 2026 bhgv
// EN: Source-built PBJ declarations, last output and transactional rejection.
// RU: Объявления PBJ из исходников, последний выход и транзакционный отказ.
package
{
    import flash.display.BitmapData;
    import flash.display.MovieClip;
    import flash.display.Shader;
    import flash.display.ShaderData;
    import flash.display.ShaderJob;
    import flash.display.ShaderParameter;
    import flash.utils.ByteArray;
    import flash.utils.Endian;


    // EN: Exercise the same native descriptor and plan APIs in both VM modes.
    // RU: Проверить общие нативные API описаний и плана в обоих режимах VM.
    public final class ShaderDeclarationsMovie extends MovieClip
    {
        // EN: Entry point: test descriptor classification, then render.
        // RU: Вход: проверить классификацию описаний, затем отрисовать.
        public function ShaderDeclarationsMovie()
        {
            super(); // EN: Create the display object; RU: создать объект сцены.
            checkQualifiers(); // EN: All 256 byte values; RU: все 256 байтовых значений.
            checkJobs(); // EN: Exercise output selection; RU: проверить выбор выхода.
        }


        // EN: Create a header buffer with wire version 1, owned by the caller.
        // RU: Создать буфер заголовка с версией 1 во владении вызывающего.
        private function header():ByteArray
        {
            var b:ByteArray = new ByteArray(); // EN: Original source buffer; RU: исходный буфер.
            b.endian = Endian.LITTLE_ENDIAN; // EN: Version word encoding; RU: порядок байтов версии.
            b.writeByte(0xa5); // EN: VERSION tag; RU: тег VERSION.
            b.writeInt(1); // EN: Explicit PBJ version; RU: явная версия PBJ.
            return b; // EN: Transfer managed reference; RU: вернуть управляемую ссылку.
        }


        // EN: Append a float register declaration with q/type/reg/name and
        // contiguous high lane mask; b's cursor advances. No external files.
        // RU: Добавить объявление float с q/type/reg/name и старшими каналами;
        // позиция b продвигается. Внешние файлы не нужны.
        private function parameter(b:ByteArray, q:int, type:int, reg:int, name:String):void
        {
            b.endian = Endian.LITTLE_ENDIAN; // EN: Register index LE; RU: индекс в LE.
            b.writeByte(0xa1); // EN: Declaration tag; RU: тег объявления.
            b.writeByte(q); // EN: Raw qualifier, not a coerced bool; RU: сырой квалификатор.
            b.writeByte(type); // EN: Scalar/vector width 1..4; RU: ширина 1..4.
            b.writeShort(reg); // EN: Register number, not public index; RU: номер регистра.
            b.writeByte(15 & (15 << (4 - type))); // EN: R..A mask; RU: маска R..A.
            b.writeUTFBytes(name); // EN: Counted UTF-8 bytes; RU: байты UTF-8.
            b.writeByte(0); // EN: Wire name terminator; RU: терминатор имени.
        }


        // EN: Load value into a single float channel of register reg.
        // RU: Загрузить value в один float-канал lane регистра reg.
        private function load(b:ByteArray, reg:int, lane:int, value:Number):void
        {
            b.endian = Endian.LITTLE_ENDIAN; // EN: Register address LE; RU: адрес в LE.
            b.writeByte(0x32); // EN: LOAD immediate opcode; RU: код LOAD.
            b.writeShort(reg); // EN: Destination register; RU: регистр назначения.
            b.writeByte(0x80 >> lane); // EN: One destination lane; RU: один канал назначения.
            b.endian = Endian.BIG_ENDIAN; // EN: Float immediate BE; RU: float в BE.
            b.writeFloat(value); // EN: Binary32 value; RU: значение binary32.
        }


        // EN: Count admitted lone outputs and public inputs independently.
        // RU: Независимо посчитать одиночные выходы и открытые входы.
        private function checkQualifiers():void
        {
            var lone:int = 0; // EN: Admitted single declarations; RU: допущенные одиночные.
            var rejected:int = 0; // EN: Missing-output error #2004; RU: ошибка отсутствующего выхода.
            var inputs:int = 0; // EN: Accessible input descriptors; RU: доступные входы.
            var hidden:int = 0; // EN: Hidden output descriptor; RU: скрытый выход.
            var unexpected:int = 0; // EN: Do not silently ignore unexpected errors; RU: учёт неожиданных ошибок.
            for (var q:int = 0; q < 256; ++q)
            {
                var b:ByteArray = header(); // EN: Independent test buffer; RU: отдельный буфер.
                parameter(b, q, 1, 7, "candidate"); // EN: Lone declaration; RU: одиночное объявление.
                try
                {
                    new ShaderData(b); // EN: This should succeed only for q=2; RU: успех только при q=2.
                    if (q == 2)
                    {
                        ++lone; // EN: Known valid output; RU: известный допустимый выход.
                    }
                    else
                    {
                        ++unexpected; // EN: Missing-output acceptance is wrong; RU: ошибочный допуск без выхода.
                    }
                }
                catch (e:Error)
                {
                    if (q != 2 && e is ArgumentError && e.errorID == 2004)
                    {
                        ++rejected; // EN: Expected API error; RU: ожидаемая ошибка API.
                    }
                    else
                    {
                        ++unexpected; // EN: Check error class and ID; RU: контроль класса и кода.
                    }
                }

                // EN: Append a definite output; q=2 hides candidate, all
                // other values expose it as ShaderParameter.
                // RU: Добавить явный выход; q=2 скрывает candidate,
                // остальные значения открывают его как ShaderParameter.
                parameter(b, 2, 1, 3, "result");
                var d:ShaderData = new ShaderData(b); // EN: Root through AS local; RU: удержание локальной AS.
                if (q == 2 && d.candidate === undefined)
                {
                    ++hidden; // EN: Earlier output is still hidden; RU: прежний выход скрыт.
                }
                else if (q != 2 && d.candidate is ShaderParameter && d.candidate.index == 0)
                {
                    ++inputs; // EN: Input descriptor retains ordinal; RU: вход сохраняет индекс.
                }
                else
                {
                    ++unexpected; // EN: Incorrect exposure; RU: неверная видимость.
                }
            }
            trace("qualifiers", lone, rejected, inputs, hidden, unexpected); // EN: Aggregate exact counts; RU: точные итоги.
        }


        // EN: Produce distinct register outputs in non-increasing wire order.
        // Last output is not the highest register; its arity can be scalar.
        // RU: Различные регистры выхода в убывающем порядке объявления.
        // Последний — не максимальный регистр; его арность может быть 1.
        private function multiple(channels:int):ByteArray
        {
            var b:ByteArray = header(); // EN: Fresh program; RU: новая программа.
            parameter(b, 2, 4, 9, "first"); // EN: Earlier RGBA result; RU: прежний RGBA выход.
            parameter(b, 2, 2, 5, "middle"); // EN: Earlier distinct result; RU: другой прежний выход.
            parameter(b, 2, channels, 3, "last"); // EN: The published result; RU: публикуемый выход.
            for (var i:int = 0; i < 4; ++i)
            {
                load(b, 9, i, 1); // EN: Deliberately different RGBA; RU: намеренно иной RGBA.
            }
            load(b, 5, 0, 0.125); // EN: Distinct intermediate output; RU: другой промежуточный выход.
            load(b, 5, 1, 0.25); // EN: Complete its two cells; RU: заполнить две ячейки.
            var colors:Array = [0.25, 0.5, 0.75, 1]; // EN: Last RGBA values; RU: значения последнего RGBA.
            for (i = 0; i < channels; ++i)
            {
                load(b, 3, i, colors[i]); // EN: Only selected channel count; RU: только выбранное число каналов.
            }
            return b; // EN: Bytes retained by Shader through copy; RU: Shader сохранит копию.
        }


        // EN: Execute to BitmapData and Vector, then verify rejection
        // preserves previously published ShaderData.
        // RU: Выполнить в BitmapData и Vector, затем проверить сохранение
        // прежнего ShaderData при отказе.
        private function checkJobs():void
        {
            var shader:Shader = new Shader(multiple(4)); // EN: Three output declarations; RU: три выхода.
            var pixels:BitmapData = new BitmapData(1, 1, true, 0); // EN: Own one pixel; RU: один пиксель.
            var job:ShaderJob = new ShaderJob(shader, pixels); // EN: Target dimensions from bitmap; RU: размеры BitmapData.
            job.start(true); // EN: Synchronous shared native executor; RU: общий синхронный исполнитель.
            trace("pixel", pixels.getPixel32(0, 0).toString(16)); // EN: Read ARGB; RU: прочитать ARGB.
            pixels.dispose(); // EN: Release raster storage; RU: освободить растр.
            var raw:Vector.<Number> = new Vector.<Number>(); // EN: Numeric target; RU: числовая цель.
            job.shader = new Shader(multiple(1)); // EN: Last output arity changes to 1; RU: арность последнего 1.
            job.target = raw; // EN: Replace target; RU: заменить цель.
            job.width = 2; // EN: Two samples; RU: две выборки.
            job.height = 1; // EN: One row; RU: одна строка.
            job.start(true); // EN: Publish raw scalar cells; RU: опубликовать скаляры.
            trace("raw", raw.length, raw[0], raw[1]); // EN: Last declaration determines arity; RU: арность последнего.
            var old:ShaderData = shader.data; // EN: Retain identity of prior data; RU: сохранить идентичность данных.
            var missing:ByteArray = header(); // EN: Well-framed bytes without an output; RU: корректная структура без выхода.
            parameter(missing, 1, 1, 0, "input"); // EN: Input only; RU: лишь вход.
            try
            {
                shader.byteCode = missing; // EN: Must fail before publication; RU: отказ до публикации.
                trace("unexpected replacement"); // EN: Explicit negative witness; RU: признак неверного успеха.
            }
            catch (e:ArgumentError)
            {
                trace("rollback", e.errorID, shader.data === old); // EN: Previous data remains; RU: прежние данные сохранены.
            }
        }
    }
}
