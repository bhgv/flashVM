// Copyright (c) 2026 bhgv
// EN: Check PCM security independently from successful decoding and byte-array mutation.
// RU: Проверить защиту PCM независимо от успешного декодирования и изменения ByteArray.
package
{
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.media.Sound;
    import flash.net.URLRequest;
    import flash.utils.ByteArray;


    public final class SoundExtractDeniedMovie extends MovieClip
    {
        private var foreign:Sound = new Sound();
        private var unknown:Sound = new Sound();


        // EN: Each admitted GET completes with either foreign or absent final provenance.
        // RU: Каждый принятый GET завершается чужим или отсутствующим конечным источником.
        public function SoundExtractDeniedMovie()
        {
            super();
            foreign.addEventListener(Event.COMPLETE, checked);
            unknown.addEventListener(Event.COMPLETE, checked);
            foreign.load(new URLRequest("foreign.mp3"));
            unknown.load(new URLRequest("unknown.mp3"));
        }


        // EN: On decoded completion, forbid bytes without an admitted origin and keep the target intact.
        // RU: После декодирования запретить байты без разрешённого источника и сохранить буфер.
        private function checked(event:Event):void
        {
            var sound:Sound = Sound(event.target);
            var bytes:ByteArray = new ByteArray();
            bytes.writeByte(55);
            var denied:uint = 0;
            try
            {
                sound.extract(bytes, 2);
            }
            catch (error:SecurityError)
            {
                denied = error.errorID;
            }
            trace(sound.url, denied, bytes.position, bytes.length, bytes[0]);
        }
    }
}
