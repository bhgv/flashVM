/* Copyright (c) 2026 bhgv
 * EN: Check SoundMixer waveform, frequency bins and protected reads.
 * RU: Сверить отсчёты, спектр и защищённое чтение SoundMixer.
 */
package demo
{
    import flash.display.Sprite;
    import flash.media.SoundMixer;
    import flash.utils.ByteArray;
    import flash.utils.Endian;

    public final class Player9SpectrumMovie extends Sprite
    {
        /* EN: Exercise both channels, stretching, byte order and atomic refusal.
         * RU: Проверить оба канала, растяжение, порядок байтов и атомарный отказ. */
        public function Player9SpectrumMovie()
        {
            var bytes:ByteArray = new ByteArray();
            bytes.length = 3000;
            bytes.position = 2999;
            trace("available", SoundMixer.areSoundsInaccessible());
            SoundMixer.computeSpectrum(bytes);
            trace("shape", bytes.length, bytes.position, bytes.endian);
            bytes.position = 4;
            trace("wave left", bytes.readFloat());
            bytes.position = 1028;
            trace("wave right", bytes.readFloat());

            bytes.endian = Endian.LITTLE_ENDIAN;
            SoundMixer.computeSpectrum(bytes, false, 3);
            bytes.position = 8;
            trace("stretch", bytes.readFloat(), bytes.readFloat(), bytes.endian);

            SoundMixer.computeSpectrum(bytes, true, 1);
            trace("fft left", Math.round(bytes.readFloat() * 1000), bytes.readFloat() > 0, bytes.readFloat());
            bytes.position = 1024;
            trace("fft right", Math.round(bytes.readFloat() * 1000));
            trace("restricted", SoundMixer.areSoundsInaccessible());
            bytes.position = 1024;
            try
            {
                SoundMixer.computeSpectrum(bytes);
                trace("unexpected spectrum");
            }
            catch (denied:SecurityError)
            {
                trace("denied", denied.errorID, bytes.position, bytes.length, Math.round(bytes.readFloat() * 1000));
            }
            try
            {
                SoundMixer.computeSpectrum(null);
                trace("unexpected null");
            }
            catch (missing:TypeError)
            {
                trace("null", missing.errorID);
            }
        }
    }
}
