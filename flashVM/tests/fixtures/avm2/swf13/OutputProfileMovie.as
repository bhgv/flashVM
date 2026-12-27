// Copyright (c) 2026 bhgv
// EN: Probe new native names without static references.
// RU: Проверить новые имена без статических ссылок.
package
{
    import flash.display.MovieClip;
    import flash.system.ApplicationDomain;
    import flash.net.Socket;

    public final class OutputProfileMovie extends MovieClip
    {
        public function OutputProfileMovie()
        {
            super();
            stop();
            var socket:Object = new Socket();
            var present:Boolean = ApplicationDomain.currentDomain.hasDefinition("flash.events.OutputProgressEvent");
            var pending:Boolean = "bytesPending" in socket;
            trace("profile", present, pending, socket.hasOwnProperty("bytesPending"),
                socket.propertyIsEnumerable("bytesPending"));
            // EN: The C host inspects the uncaught typed exception.
            // RU: Хост на C проверяет неперехваченное типизированное исключение.
            socket["bytesPending"] = 1;
        }
    }
}
