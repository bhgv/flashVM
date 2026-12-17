/* Copyright (c) 2026 bhgv
 * EN: Check the container bridge, IME preferences and the AVM1 loader restriction.
 * RU: Проверить мост контейнера, настройки IME и ограничение загрузки AVM1.
 */
package demo
{
    import flash.display.Loader;
    import flash.display.Sprite;
    import flash.events.Event;
    import flash.events.IOErrorEvent;
    import flash.external.ExternalInterface;
    import flash.net.URLRequest;
    import flash.system.IME;
    import flash.system.Security;
    import flash.utils.ByteArray;

    public final class Player9HostPolicyMovie extends Sprite
    {
        /* EN: Exercise the bridge with the fixture's current container binding.
         * RU: Проверить мост с текущим подключением контейнера. */
        public function Player9HostPolicyMovie()
        {
            trace("external", ExternalInterface.available, ExternalInterface.objectID === null,
                ExternalInterface.marshallExceptions);
            if (ExternalInterface.available)
            {
                trace("host reply", ExternalInterface.call("double", 21));
                ExternalInterface.addCallback("plus", function(value:int):int { return value + 1; });
                ExternalInterface.addCallback("discarded", function():int { return 7; });
                ExternalInterface.addCallback("discarded", null);
                ExternalInterface.addCallback("fault", function():void { throw new Error("external", 73); });
                ExternalInterface.addCallback("marshal", function():void
                {
                    ExternalInterface.marshallExceptions = true;
                });
                trace("host fault suppressed", ExternalInterface.call("fault") === null);
                ExternalInterface.marshallExceptions = true;
                try
                {
                    ExternalInterface.call("fault");
                }
                catch (hostError:*)
                {
                    trace("host fault", hostError);
                }
            }
            else
            {
                try
                {
                    ExternalInterface.call("double", 21);
                }
                catch (callError:Error)
                {
                    trace("unavailable call", callError.errorID);
                }
                try
                {
                    ExternalInterface.addCallback("plus", function(value:int):int { return value + 1; });
                }
                catch (registrationError:Error)
                {
                    trace("unavailable callback", registrationError.errorID);
                }
            }
            ExternalInterface.marshallExceptions = !ExternalInterface.marshallExceptions;
            trace("marshalling", ExternalInterface.marshallExceptions);
            ime();
            legacyLoader();
            socketPolicy();
        }

        /* EN: Exercise typed policy arguments and scope a duplicate endpoint registration.
         * RU: Проверить типы аргументов политики и повторную регистрацию адреса. */
        private function socketPolicy():void
        {
            try
            {
                Security.loadPolicyFile(null);
            }
            catch (invalid:TypeError)
            {
                trace("policy null", invalid.errorID);
            }
            Security.loadPolicyFile("xmlsocket://policy.test:4321/");
            Security.loadPolicyFile("xmlsocket://policy.test:4321");
            Security.loadPolicyFile("xmlsocket://policy.test:0");
            trace("policy queued");
        }


        /* EN: Read and change IME preferences in a profile without a converter.
         * RU: Прочитать и изменить настройки IME в профиле без преобразования. */
        private function ime():void
        {
            var service:Object = IME;
            trace("ime default", service.conversionMode, service.constructOK === undefined);
            service.enabled = true;
            service.constructOK = true;
            trace("ime requested", service.enabled, service.constructOK);
            service.enabled = false;
            trace("ime disabled", service.enabled);
            try { service.conversionMode = "ALPHANUMERIC_HALF"; }
            catch (modeError:Error) { trace("ime mode", modeError.errorID, service.conversionMode); }
            try { service.conversionMode = null; }
            catch (nullError:TypeError) { trace("ime null", nullError.errorID); }
            try { service.setCompositionString("sample"); }
            catch (compositionError:Error) { trace("ime composition", compositionError.errorID); }
            try { service.doConversion(); }
            catch (convertError:Error) { trace("ime convert", convertError.errorID); }
        }


        /* EN: Verify both rejection paths and then retry a byte load with the restriction lifted.
         * RU: Проверить два пути отказа и повторить загрузку байтов после снятия запрета. */
        private function legacyLoader():void
        {
            var policy:Object = Security;
            var loader:Loader = new Loader();
            var oldMovie:ByteArray = new ByteArray();
            for each (var byte:int in [70, 87, 83, 6, 23, 0, 0, 0, 96, 0, 50, 0, 0, 37,
                                       128, 0, 12, 1, 0, 64, 0, 0, 0])
            {
                oldMovie.writeByte(byte);
            }
            trace("legacy default", policy.disableAVM1Loading);
            policy.disableAVM1Loading = true;
            try { loader.loadBytes(oldMovie); }
            catch (blocked:SecurityError)
            {
                trace("legacy blocked", blocked.errorID, loader.content === null, policy.disableAVM1Loading);
            }
            loader.contentLoaderInfo.addEventListener(IOErrorEvent.IO_ERROR, function(e:IOErrorEvent):void
            {
                trace("legacy VFS blocked", loader.content === null, policy.disableAVM1Loading);
                policy.disableAVM1Loading = false;
                loader.loadBytes(oldMovie);
            });
            loader.contentLoaderInfo.addEventListener(Event.COMPLETE, function(e:Event):void
            {
                trace("legacy allowed", loader.content !== null, policy.disableAVM1Loading);
            });
            loader.load(new URLRequest("legacy.swf"));
            addChild(loader);
        }
    }
}
