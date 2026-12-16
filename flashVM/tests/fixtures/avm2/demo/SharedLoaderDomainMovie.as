// Copyright (c) 2026 bhgv
// EN: Load successive SWFs into one explicit ApplicationDomain and check retained definitions.
// RU: Загрузить последовательные SWF в один ApplicationDomain и проверить сохранённые определения.
package demo
{
    import flash.display.Loader;
    import flash.display.MovieClip;
    import flash.events.Event;
    import flash.events.IOErrorEvent;
    import flash.system.ApplicationDomain;
    import flash.system.LoaderContext;
    import flash.utils.ByteArray;

    public class SharedLoaderDomainMovie extends MovieClip
    {
        private var domain:ApplicationDomain; // Shared explicit target with its own parent.
        private var first:Loader; // Loader for the initial SWF.
        private var second:Loader; // Loader for the peer SWF.
        private var initial:Class; // First definition retained across the second load and unload.
        private var isolated:Loader; // A sibling scope without the base definition.
        private var peerBytes:ByteArray; // Same input for the isolated and shared load.
        private var derived:Class; // Exact subclass token kept after the original clip unloads.

        // EN: Start the first load and retain its Loader until after the peer arrives.
        // RU: Запустить первую загрузку и удержать её Loader до появления второго SWF.
        public function SharedLoaderDomainMovie()
        {
            domain = new ApplicationDomain(ApplicationDomain.currentDomain);
            first = new Loader();
            second = new Loader();
            first.contentLoaderInfo.addEventListener(Event.COMPLETE, loadPeer);
            first.contentLoaderInfo.addEventListener(Event.UNLOAD, unloaded);
            second.contentLoaderInfo.addEventListener(Event.COMPLETE, loaded);
            second.contentLoaderInfo.addEventListener(IOErrorEvent.IO_ERROR, failed);
            first.loadBytes(decode(LoaderBytesData.swf), new LoaderContext(false, domain));
        }

        // EN: Convert build-generated hex to the byte buffer expected by Loader.
        // RU: Преобразовать шестнадцатеричные данные сборки в буфер для Loader.
        private function decode(hex:String):ByteArray
        {
            var result:ByteArray = new ByteArray();
            for (var i:int = 0; i < hex.length; i += 2)
            {
                var high:int = hex.charCodeAt(i);
                var low:int = hex.charCodeAt(i + 1);
                result.writeByte((high < 97 ? high - 48 : high - 87) * 16 + (low < 97 ? low - 48 : low - 87));
            }
            return result;
        }

        // EN: Save the published definition and then submit the second SWF.
        // RU: Сохранить опубликованное определение и затем отправить второй SWF.
        private function loadPeer(event:Event):void
        {
            initial = domain.getDefinition("demo.LoaderBytesChild") as Class;
            trace("before peer", initial != null, domain.hasDefinition("demo.LoaderDomainPeer"));
            isolated = new Loader();
            isolated.contentLoaderInfo.addEventListener(IOErrorEvent.IO_ERROR, rejected);
            isolated.contentLoaderInfo.addEventListener(Event.COMPLETE, failed);
            peerBytes = decode(LoaderBytesData.peer);
            isolated.loadBytes(peerBytes, new LoaderContext(false));
        }

        // EN: Retry in the scope that already publishes the base definition.
        // RU: Повторить загрузку в домене, где уже опубликован базовый класс.
        private function rejected(event:IOErrorEvent):void
        {
            trace("isolated base unavailable", isolated.content == null,
                !ApplicationDomain.currentDomain.hasDefinition("demo.LoaderCrossDerived"));
            isolated = null;
            second.loadBytes(peerBytes, new LoaderContext(false, domain));
            peerBytes = null;
        }

        // EN: Verify facade identity, both publications and retained definitions after unload.
        // RU: Проверить идентичность домена, обе публикации и определения после выгрузки.
        private function loaded(event:Event):void
        {
            trace("shared", first.contentLoaderInfo.applicationDomain === domain,
                second.contentLoaderInfo.applicationDomain === domain,
                domain.getDefinition("demo.LoaderBytesChild") === initial,
                domain.hasDefinition("demo.LoaderDomainPeer"), domain.hasDefinition("demo.SharedLoaderDomainMovie"));
            derived = domain.getDefinition("demo.LoaderCrossDerived") as Class;
            first.unload();
        }

        // EN: Recheck both definitions once the original content has been removed.
        // RU: Повторно проверить определения после удаления исходного содержимого.
        private function unloaded(event:Event):void
        {
            trace("kept", domain.getDefinition("demo.LoaderBytesChild") === initial,
                domain.hasDefinition("demo.LoaderDomainPeer"), domain.getDefinition("demo.priorCount"));
            var instance:* = new initial();
            trace("retained class instance", instance instanceof initial, instance.offset(1));
            var child:* = new derived(10);
            trace("retained cross SWF instance", child is initial, child.self() === child, child.dispatchOffset(1));
            stop();
        }

        // EN: Give the harness an explicit failure if the second load is rejected.
        // RU: Сообщить проверке об ошибке, если вторая загрузка отклонена.
        private function failed(event:Event):void
        {
            trace("peer load failed");
            stop();
        }
    }
}
