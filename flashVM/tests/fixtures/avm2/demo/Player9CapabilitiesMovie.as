/* Copyright (c) 2026 bhgv
 * EN: Check typed Capabilities values and the Player 9 URL fields for a host profile.
 * RU: Сверить типизированные свойства Capabilities и поля URL Player 9 для профиля хоста.
 */
package demo
{
    import flash.display.MovieClip;
    import flash.net.URLVariables;
    import flash.system.Capabilities;
    import flash.ui.Keyboard;

    public class Player9CapabilitiesMovie extends MovieClip
    {


        /* EN: Check the owner viewport and extract serverString for independent URL parsing.
         * RU: Сверить размеры области хоста и независимо разобрать URL из serverString. */
        public function Player9CapabilitiesMovie()
        {
            var raw:String = Capabilities.serverString;
            var fields:URLVariables = new URLVariables(raw);
            trace("viewport", Capabilities.screenResolutionX, Capabilities.screenResolutionY,
                fields.R, Capabilities.screenDPI, Capabilities.pixelAspectRatio, Capabilities.screenColor);
            trace("host", Capabilities.hasAudio, Capabilities.hasStreamingAudio, Capabilities.hasMP3,
                Capabilities.hasEmbeddedVideo, Capabilities.isDebugger, Capabilities.isEmbeddedInAcrobat);
            trace("availability", Capabilities.hasAccessibility, Capabilities.hasAudioEncoder, Capabilities.hasIME,
                Capabilities.hasPrinting, Capabilities.hasScreenBroadcast, Capabilities.hasScreenPlayback,
                Capabilities.hasStreamingVideo, Capabilities.hasTLS, Capabilities.hasVideoEncoder,
                Capabilities.avHardwareDisable, Capabilities.localFileReadDisable);
            trace("identity", fields.OS === Capabilities.os, fields.M === Capabilities.manufacturer,
                fields.PT === Capabilities.playerType, fields.L === Capabilities.language, fields.V === Capabilities.version,
                raw.indexOf("%20") >= 0, raw.indexOf("%2C") >= 0);
            trace("settings", flags(fields), Number(fields.DP) === Capabilities.screenDPI,
                Number(fields.AR) === Capabilities.pixelAspectRatio, fields.COL === Capabilities.screenColor);
            trace("keyboard", Keyboard.capsLock, Keyboard.numLock, Keyboard.isAccessible());
        }


        /* EN: Compare each short wire key with its public Boolean property.
         * RU: Сравнить каждый короткий ключ с его открытым логическим свойством. */
        private function flags(fields:URLVariables):Boolean
        {
            var names:Array = ["hasAudio", "hasAudioEncoder", "hasAccessibility", "avHardwareDisable",
                "hasEmbeddedVideo", "hasIME", "hasMP3", "hasPrinting", "hasScreenBroadcast",
                "hasScreenPlayback", "hasStreamingAudio", "hasStreamingVideo", "hasTLS",
                "hasVideoEncoder", "isDebugger", "localFileReadDisable"];
            var keys:Array = ["A", "AE", "ACC", "AVD", "EV", "IME", "MP3", "PR", "SB", "SP", "SA", "SV",
                "TLS", "VE", "DEB", "LFD"];
            var reported:* = Capabilities;
            for (var i:int = 0; i < keys.length; ++i)
            {
                if (fields[keys[i]] !== (reported[names[i]] ? "t" : "f"))
                {
                    return false;
                }
            }
            return true;
        }
    }
}
