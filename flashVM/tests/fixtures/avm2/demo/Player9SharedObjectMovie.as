/* Copyright (c) 2026 bhgv
 * EN: Exercise local SharedObject persistence across different playback contexts.
 * RU: Проверить локальный SharedObject между разными сеансами воспроизведения.
 */
package demo
{
    import flash.display.MovieClip;
    import flash.net.ObjectEncoding;
    import flash.net.SharedObject;
    import flash.net.SharedObjectFlushStatus;
    import flash.xml.XMLDocument;

    public class Player9SharedObjectMovie extends MovieClip
    {
        /* EN/RU: Open the same record in the writer and reader contexts. / Открыть запись в двух сеансах. */
        public function Player9SharedObjectMovie()
        {
            var local:SharedObject = SharedObject.getLocal("player9-storage");
            trace("same", local === SharedObject.getLocal("player9-storage"), local.data is Object);
            var defaultClient:Boolean = local.client === local;
            var client:Object = {transientName:"callback"};
            local.client = client;
            var rejected:Boolean = false;
            try
            {
                local.client = null;
            }
            catch (error:TypeError)
            {
                rejected = error.errorID == 2007;
            }
            trace("client", defaultClient, local.client === client, rejected,
                SharedObject.getLocal("player9-storage").client === client, !("client" in local.data));
            if (local.data.nested === undefined)
            {
                write(local);
            }
            else
            {
                var mode:uint = local.objectEncoding;
                local.objectEncoding = ObjectEncoding.AMF0;
                trace("restored", mode, local.data.nested.label, local.data.nested.count, local.data.nested[3],
                    local.data["ключ"], local.data.alias === local.data.nested,
                    "omitted" in local.data, "nullValue" in local.data, local.size > 0);
                trace("xml", local.data.xml.toString());
                checkAdmin(local);
                local.clear();
                trace("cleared", "nested" in local.data, local.size);
            }
        }

        /* EN: Check movie-level refusal with an existing persisted record.
         * RU: Проверить отказ на уровне фильма при наличии сохранённой записи. */
        private function checkAdmin(local:SharedObject):void
        {
            var bytes:uint = local.size;
            for each (var url:String in ["", "/", null])
            {
                try
                {
                    SharedObject.getDiskUsage(url);
                    trace("unexpected usage");
                }
                catch (usage:Error)
                {
                    trace("usage", usage.name, usage.errorID);
                }
                try
                {
                    SharedObject.deleteAll(url);
                    trace("unexpected delete");
                }
                catch (deletion:Error)
                {
                    trace("delete", deletion.name, deletion.errorID);
                }
            }
            trace("retained", local.size == bytes, local.data.nested.count);
        }


        /* EN/RU: Persist a graph and leave a nested change for session-end writeback. / Сохранить граф и изменить вложение. */
        private function write(local:SharedObject):void
        {
            local.objectEncoding = ObjectEncoding.AMF0;
            var nested:Object = {label:"saved", count:1};
            nested[3] = 9;
            local.setProperty("nested", nested);
            local.setProperty("alias", nested);
            local.setProperty("ключ", 7);
            local.setProperty("omitted", 0);
            local.setProperty("nullValue", false);
            trace("inserted", local.data.nested === nested, local.data["ключ"], local.data.omitted,
                local.data.nullValue);
            local.setProperty("omitted");
            local.setProperty("nullValue", null);
            trace("deleted", "omitted" in local.data, "nullValue" in local.data, local.size > 0);
            var error:int;
            try
            {
                local.flush(256);
            }
            catch (e:Error)
            {
                error = e.errorID;
            }
            trace("retry", error, local.flush(256) === SharedObjectFlushStatus.FLUSHED);
            nested.count = 2;
            local.data.xml = new XMLDocument("<legacy/>");
        }
    }
}
