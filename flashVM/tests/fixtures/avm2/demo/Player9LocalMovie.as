/* Copyright (c) 2026 bhgv
 * EN: Exercise typed LocalConnection from separate source origins and owner contexts.
 * RU: Проверить типизированный LocalConnection из разных источников и контекстов.
 */
package demo
{
    import flash.display.MovieClip;
    import flash.events.StatusEvent;
    import flash.net.LocalConnection;

    public final class Player9LocalMovie extends MovieClip
    {
        private var keep:Array = [];
        private var sender:LocalConnection;
        private var statuses:int;


        /* EN: Choose the role from independently assigned native movie provenance.
         * RU: Выбрать роль по происхождению фильма, заданному нативным хостом. */
        public function Player9LocalMovie()
        {
            var url:String = loaderInfo.url;
            if (url.indexOf("receiver.test") >= 0)
            {
                trace("params", loaderInfo.parameters.label);
                receiver();
            }
            else
            {
                sender = new LocalConnection();
                sender.addEventListener(StatusEvent.STATUS, status);
                sender.send("_player9_closed", "accept", "closed", 12);
                sender.send("_player9_ungranted", "accept", "blocked", 13);
                sender.send("_player9_secure", "accept", "secure", 14);
                sender.send("_player9_any", "accept", "insecure", 15);
                trace("sender", sender.domain, sender.client === sender);
            }
        }


        /* EN: Report the typed receipt with its original sender identity and delivery order.
         * RU: Вывести типизированный ответ с исходным отправителем и порядком доставки. */
        private function status(event:StatusEvent):void
        {
            trace("receipt", ++statuses, event.level, event.target === sender);
        }


        /* EN: Register four channels, then close one and leave three different authorization rules.
         * RU: Зарегистрировать четыре канала, закрыть один и оставить три правила допуска. */
        private function receiver():void
        {
            var method:Function = function(label:String, value:int):void {
                trace("called", label, value, this.marker);
            };
            for each (var name:String in ["_player9_closed", "_player9_ungranted",
                                          "_player9_secure", "_player9_any"])
            {
                var channel:LocalConnection = new LocalConnection();
                var client:Object = {accept: method, marker: name};
                channel.client = client;
                channel.connect(name);
                trace("client", channel.client === client);
                keep.push(channel);
            }
            keep[0].close();
            LocalConnection(keep[2]).allowDomain("SENDER.TEST");
            LocalConnection(keep[3]).allowInsecureDomain("sender.test");
        }
    }
}
