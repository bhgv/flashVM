/* Copyright (c) 2026 bhgv
 * EN: Drive a SharedObject subscription and a client callback on an admitted RTMP application.
 * RU: Проверить подписку SharedObject и callback клиента в разрешённом приложении RTMP.
 */
package demo
{
    import flash.display.Sprite;
    import flash.events.SyncEvent;
    import flash.net.NetConnection;
    import flash.net.SharedObject;

    [SWF(width="8", height="8", frameRate="24")]
    public final class Player9RemoteSharedMovie extends Sprite
    {
        private static const endpoint:String = "rtmp://127.0.0.1:19350/live"; /* Replaceable loopback test port. */
        private var connection:NetConnection; /* Open application. */
        private var shared:SharedObject; /* Bound remote data. */
        private var initial:Boolean; /* Initial revision validated by the script. */
        private var accepted:Boolean; /* The peer acknowledged the sent data. */


        /* EN: Connect before the asynchronous application's success event.
         * RU: Подписаться до получения асинхронного события подключения приложения. */
        public function Player9RemoteSharedMovie()
        {
            connection = new NetConnection();
            connection.connect(endpoint);
            shared = SharedObject.getRemote("fixture", endpoint, true);
            trace("empty", shared.data.remote === undefined);
            shared.objectEncoding = 0;
            shared.client = {finish: finish};
            shared.addEventListener(SyncEvent.SYNC, synchronized);
            shared.connect(connection);
        }


        /* EN: Submit an AMF0 slot and an AVMPlus callback after checking the initial revision.
         * RU: Отправить поле AMF0 и callback AVMPlus после проверки начальной версии. */
        private function synchronized(event:SyncEvent):void
        {
            if (!initial)
            {
                if (event.target !== shared || shared.data.remote !== 7 || shared.data.decoy !== undefined ||
                    event.changeList.length != 2 || event.changeList[0].code != "clear" ||
                    event.changeList[1].name != "remote")
                {
                    throw new Error("Initial sync is inconsistent");
                }
                initial = true;
                shared.fps = 0;
                shared.data.local = 9;
                shared.setDirty("local");
                trace("initial", shared.data.remote, shared.flush());
                shared.objectEncoding = 3;
                shared.send("ready", "ok");
            }
            else if (event.changeList.length == 1 && event.changeList[0].code == "success" &&
                     event.changeList[0].name == "local")
            {
                accepted = true;
                trace("accepted", shared.data.local);
                shared.fps = 20;
                shared.setProperty("timed", 4);
            }
        }


        /* EN: Close the subscription while leaving the application available to another command.
         * RU: Закрыть подписку, оставив приложение доступным для другой команды. */
        private function finish(message:String):void
        {
            if (!accepted || message != "done" || !connection.connected || shared.data.timed !== 4)
            {
                throw new Error("Remote message arrived outside the live subscription");
            }
            shared.close();
            trace("finished", shared.data.local, connection.connected);
            connection.call("afterShared", null, 9);
        }
    }
}
