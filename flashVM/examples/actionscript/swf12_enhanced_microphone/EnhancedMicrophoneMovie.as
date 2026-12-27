// Copyright (c) 2026 bhgv
// EN: Request settings without treating device negotiation as instantaneous.
// RU: Запросить настройки без предположения о мгновенной реакции устройства.
package
{
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.media.Microphone;
    import flash.media.MicrophoneEnhancedMode;
    import flash.media.MicrophoneEnhancedOptions;

    public final class EnhancedMicrophoneMovie extends MovieClip
    {
        private var selected:Microphone;

        public function EnhancedMicrophoneMovie()
        {
            super();
            stop();
            var defaults:MicrophoneEnhancedOptions = new MicrophoneEnhancedOptions();
            trace("defaults", defaults.mode, defaults.echoPath, defaults.nonLinearProcessing,
                  defaults.isVoiceDetected, defaults.hasOwnProperty("mode"),
                  defaults.propertyIsEnumerable("mode"));
            var ordinary:Microphone = Microphone.getMicrophone();
            selected = Microphone.getEnhancedMicrophone();
            trace("devices", ordinary !== null, selected !== null,
                  Microphone.getEnhancedMicrophone(7) === null);
            if (ordinary !== null)
            {
                trace("options", ordinary.enhancedOptions !== null,
                      "enhancedOptions" in ordinary, ordinary.hasOwnProperty("enhancedOptions"));
            }
            if (selected === null)
            {
                return;
            }

            // EN: Change a copied record. Its mutation after assignment does
            // not alter the pending request or the confirmed device settings.
            // RU: Изменить копию. Её изменение после присваивания не влияет
            // на отправленный запрос или подтверждённые параметры.
            var options:MicrophoneEnhancedOptions = selected.enhancedOptions;
            trace("same", ordinary === selected, options !== selected.enhancedOptions);
            options.mode = MicrophoneEnhancedMode.HEADSET;
            options.echoPath = 256;
            options.nonLinearProcessing = false;
            selected.enhancedOptions = options;
            options.mode = MicrophoneEnhancedMode.OFF;
            trace("before", selected.enhancedOptions.mode, selected.enhancedOptions.echoPath);
            stage.addEventListener(Event.RENDER, applied);
            stage.invalidate();
        }

        // EN: The owner fixture acknowledges the actual applied options first.
        // RU: Владелец сначала подтверждает реально применённые параметры.
        private function applied(event:Event):void
        {
            var options:MicrophoneEnhancedOptions = selected.enhancedOptions;
            trace("after", options.mode, options.echoPath, options.nonLinearProcessing,
                  options.isVoiceDetected);
        }
    }
}
