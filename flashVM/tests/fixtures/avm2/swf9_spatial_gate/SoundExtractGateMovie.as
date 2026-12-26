// Copyright (c) 2026 bhgv
// EN: Reject the SWF 10 extract trait under the SWF 9 calling profile.
// RU: Не допускать новый trait extract SWF 10 из профиля SWF 9.
package
{
    import flash.display.MovieClip;
    import flash.media.Sound;
    import flash.utils.ByteArray;


    public final class SoundExtractGateMovie extends MovieClip
    {
        // EN: Check late-bound presence, read, write, and call without loading any sound.
        // RU: Проверить наличие, чтение, запись и вызов без загрузки звука.
        public function SoundExtractGateMovie()
        {
            super();
            var sound:Object = new Sound();
            trace("gate", "extract" in sound, sound.hasOwnProperty("extract"),
                sound.propertyIsEnumerable("extract"));
            try
            {
                var bound:Function = sound["extract"];
            }
            catch (error:ReferenceError)
            {
                trace("read", error.errorID);
            }
            try
            {
                sound["extract"] = null;
            }
            catch (error:ReferenceError)
            {
                trace("write", error.errorID);
            }
            try
            {
                sound["extract"](new ByteArray(), 1);
            }
            catch (error:ReferenceError)
            {
                trace("call", error.errorID);
            }
        }
    }
}
