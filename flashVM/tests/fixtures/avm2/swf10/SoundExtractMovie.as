// Copyright (c) 2026 bhgv
// EN: Verify PCM extraction after real asynchronous decode, including independent cursors.
// RU: Проверить извлечение PCM после настоящего асинхронного декодирования, включая позиции.
package
{
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.media.Sound;
    import flash.net.URLRequest;
    import flash.utils.ByteArray;
    import flash.utils.Endian;


    public final class SoundExtractMovie extends MovieClip
    {
        private var sound:Sound = new Sound();
        private var reloaded:Boolean = false;


        // EN: Check member admission and start an asynchronous local data request.
        // RU: Проверить допуск метода и начать асинхронный локальный запрос.
        public function SoundExtractMovie()
        {
            super();
            var obj:Object = sound;
            var bound:Function = sound.extract;
            trace("traits", "extract" in obj, obj.hasOwnProperty("extract"),
                obj.propertyIsEnumerable("extract"), bound.length);
            var buffer:ByteArray = new ByteArray();
            buffer.writeByte(90);
            sound.addEventListener(Event.COMPLETE, loaded);
            sound.load(new URLRequest("tone.mp3"));
            trace("pending", bound(buffer, 1), buffer.position, buffer.length);
        }


        // EN: Compare bytes without altering either cursor.
        // RU: Сравнить байты, не меняя позиции обоих массивов.
        private function equal(a:ByteArray, b:ByteArray):Boolean
        {
            if (a.length != b.length)
            {
                return false;
            }
            for (var i:uint = 0; i < a.length; i++)
            {
                if (a[i] != b[i])
                {
                    return false;
                }
            }
            return true;
        }


        // EN: Prove source geometry, output endian, overwrite and cursor behavior.
        // RU: Проверить геометрию, порядок байтов, перезапись и позиции.
        private function loaded(event:Event):void
        {
            if (reloaded)
            {
                var beginning:ByteArray = new ByteArray();
                var explicitStart:ByteArray = new ByteArray();
                var frames:ByteArray = new ByteArray();
                trace("reload", sound.extract(beginning, 2), sound.extract(explicitStart, 2, 0),
                    equal(beginning, explicitStart), sound.extract(frames, 1000000, 0), frames.length);
                return;
            }

            var data:ByteArray = new ByteArray();
            data.length = 48;
            data[0] = 90;
            data[47] = 165;
            data.position = 1;
            var n:Number = sound.extract(data, 3, 4416);
            trace("in place", n, data.position, data.length, data[0], data[47]);
            data.position = 1;
            var left:Number = data.readFloat();
            var right:Number = data.readFloat();
            var interpolated:Number = data.readFloat();
            var other:Number = data.readFloat();
            // The independently decoded fixture gives source indices 1104 and 1105.
            // Эталон декодирования задаёт исходные отсчёты 1104 и 1105.
            trace("golden", Math.abs(left - 992 / 32768) < 0.0001, left == right,
                Math.abs(interpolated - (-2222.5 / 32768)) < 0.0001, interpolated == other);

            var nextPart:ByteArray = new ByteArray();
            var seekPart:ByteArray = new ByteArray();
            trace("cursor", sound.extract(nextPart, 4), sound.extract(seekPart, 4, 4419),
                equal(nextPart, seekPart));
            var little:ByteArray = new ByteArray();
            little.endian = Endian.LITTLE_ENDIAN;
            sound.extract(little, 2, 4416);
            little.position = 0;
            trace("endian", little.readFloat() == left, little.readFloat() == right);

            var invalid:uint = 0;
            try
            {
                sound.extract(little, -2);
            }
            catch (error:RangeError)
            {
                invalid = error.errorID;
            }
            trace("bad range", invalid, little.position, little.length);
            var again:ByteArray = new ByteArray();
            var expected:ByteArray = new ByteArray();
            trace("unchanged cursor", sound.extract(again, 1), sound.extract(expected, 1, 4418),
                equal(again, expected));

            var whole:ByteArray = new ByteArray();
            var total:Number = sound.extract(whole, 1000000, 0);
            trace("extent", total, whole.length, whole.position);
            var tail:ByteArray = new ByteArray();
            trace("eof", sound.extract(tail, 5, total - 2), sound.extract(tail, 5),
                sound.extract(tail, 1, total + 100), tail.length, tail.position);
            reloaded = true;
            sound.load(new URLRequest("reload.mp3"));
        }
    }
}
