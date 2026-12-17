// Copyright (c) 2026 bhgv
// EN: Check request state, method validation and VFS loader admission.
// RU: Проверить состояние запроса, допустимые методы и приём запросов загрузчиками VFS.
package demo
{
    import flash.display.Loader;
    import flash.display.Sprite;
    import flash.media.Sound;
    import flash.net.URLLoader;
    import flash.net.URLRequest;
    import flash.net.URLRequestHeader;
    import flash.net.URLStream;
    import flash.net.sendToURL;


    // EN: Check Player 9 record semantics without reading a remote file.
    // RU: Проверить семантику записи Player 9 без чтения удалённого файла.
    public final class Player9URLRequestMovie extends Sprite
    {
        // EN: Exercise typed and computed writes and compare two independent requests.
        // RU: Выполнить типизированные и вычисляемые записи и сравнить два отдельных запроса.
        public function Player9URLRequestMovie()
        {
            var request:URLRequest = new URLRequest("sample.swf");
            var fresh:URLRequest = new URLRequest();
            trace("default", request.url, request.method, request.contentType, request.data, request.digest,
                request.requestHeaders.length, fresh.url, request.requestHeaders !== fresh.requestHeaders);
            var body:Object = {value: 7};
            var headers:Array = [new URLRequestHeader("X-Sample", "1")];
            request.data = body;
            request.requestHeaders = headers;
            request.contentType = "text/plain";
            request.digest = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
            var urlKey:String = "url";
            request[urlKey] = "second.swf";
            trace("set", request[urlKey], request.data === body, request.requestHeaders === headers,
                request.contentType, request.digest.length, fresh.requestHeaders.length);
            methods(request);
            transport(request);
            request.url = null;
            request.requestHeaders = null;
            request.contentType = null;
            trace("null", request.url, request.requestHeaders, request.contentType);
        }


        // EN: Keep the original spelling of valid methods and reject invalid writes atomically.
        // RU: Сохранить написание допустимых методов и отклонить ошибочные записи без замены.
        private function methods(request:URLRequest):void
        {
            var key:String = "method";
            for each (var valid:String in ["GET", "get", "POST", "post"])
            {
                request[key] = valid;
                trace("method", request[key]);
            }
            for each (var invalid:String in ["Get", "PoST", "PUT", "", null])
            {
                try
                {
                    request[key] = invalid;
                    throw new Error("Accepted invalid request method");
                }
                catch (error:ArgumentError)
                {
                    trace("invalid", invalid, error.errorID, request.method);
                }
            }
        }


        // EN: Check rejected options before each VFS loader can enqueue a file access.
        // RU: Проверить отказ до постановки чтения файла в очередь каждого загрузчика VFS.
        private function transport(request:URLRequest):void
        {
            rejected("Loader POST", function():void { new Loader().load(request); });
            request.method = "get";
            rejected("URLLoader data", function():void { new URLLoader().load(request); });
            request.data = null;
            rejected("URLStream digest", function():void { new URLStream().load(request); });
            request.digest = null;
            rejected("URLStream headers", function():void { new URLStream().load(request); });
            rejected("Sound headers", function():void { new Sound().load(request); });
            rejected("sendToURL headers", function():void { sendToURL(request); });
        }


        // EN: Observe a synchronous argument error from load or fail the fixture.
        // RU: Проверить синхронную ошибку аргумента из load либо завершить тест с ошибкой.
        private function rejected(label:String, load:Function):void
        {
            try
            {
                load();
                throw new Error("Queued " + label);
            }
            catch (error:ArgumentError)
            {
                trace("VFS", label, error.errorID);
            }
        }
    }
}
